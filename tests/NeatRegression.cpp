// From an x64 Visual Studio developer prompt in the repository root:
// cl /std:c++20 /EHsc /I OOP_Project tests\NeatRegression.cpp OOP_Project\Neat.cpp OOP_Project\NeatCheckpoint.cpp
#include "Neat.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

namespace {
void check(bool passed, const char* message)
{
    if (!passed) throw std::runtime_error(message);
}

void exercise(const std::filesystem::path& record)
{
    neat::Inputs inputs{};
    for (int i = 0; i < neat::SensorCount; ++i) inputs[i] = std::sin(float(i));
    neat::Population population(19);
    std::map<int, std::pair<int, int>> historicalEdges;
    bool sawSplit = false, sawSpecies = false;
    double previousPeak = -1;
    std::optional<neat::Champion> champion;
    for (int generation = 1; generation <= 45; ++generation) {
        double peak = -1;
        check(population.generation() == generation, "generation rollover");
        sawSpecies |= population.speciesCount() > 1;
        for (int member = 0; member < neat::Population::Size; ++member) {
            const auto& genome = population.candidate();
            sawSplit |= genome.nodes.size() > neat::SensorCount + 1 + neat::ActionCount;
            std::map<int, int> positions;
            for (int node : genome.nodes)
                check(positions.emplace(node, static_cast<int>(positions.size())).second, "duplicate node");
            std::set<std::pair<int, int>> endpoints;
            int last = -1;
            for (const auto& gene : genome.genes) {
                const auto pair = std::make_pair(gene.from, gene.to);
                check(endpoints.insert(pair).second, "duplicate connection");
                check(positions.at(gene.from) < positions.at(gene.to), "cycle in network");
                check(gene.innovation > last, "unordered innovations");
                last = gene.innovation;
                check(historicalEdges.emplace(gene.innovation, pair).first->second == pair, "innovation collision");
            }
            neat::Network network(genome);
            const auto output = network.activate(inputs);
            check(network.activate(inputs) == output, "activation leaks state");
            const double fitness = 50 + 5 * output[0] + 2 * output[1] - output[2] + genome.nodes.size() * 0.12;
            if (member == 0 && generation > 1) check(previousPeak == fitness, "elite lost");
            peak = std::max(peak, fitness);
            if (!champion || fitness > champion->fitness) champion = neat::Champion{fitness, genome};
            population.finish(fitness);
        }
        previousPeak = peak;
    }
    check(sawSplit && sawSpecies, "no structural diversity");
    check(neat::saveChampion(record, *champion), "save failed");
    auto loaded = neat::loadChampion(record);
    check(loaded && loaded->fitness == champion->fitness, "record lost");
    const auto expected = neat::Network(champion->genome).activate(inputs);
    check(neat::Network(loaded->genome).activate(inputs) == expected, "checkpoint changed inference");
    neat::Champion weaker{0, population.candidate()};
    check(neat::saveChampion(record, weaker) && weaker.fitness == loaded->fitness, "record overwritten");
    neat::Population restarted(37, &loaded->genome);
    bool foundChampion = false;
    for (int i = 0; i < neat::Population::Size; ++i) {
        foundChampion |= neat::Network(restarted.candidate()).activate(inputs) == expected;
        restarted.finish(1);
    }
    check(foundChampion, "new session did not inherit champion");
    std::ofstream(record, std::ios::trunc) << "OOP_NEAT_V1 1 999999999 4";
    check(!neat::loadChampion(record), "accepted invalid save");
}
}

int main()
{
    const auto directory = std::filesystem::temp_directory_path()
        / ("oop-neat-regression-" + std::to_string(std::random_device{}()));
    if (!std::filesystem::create_directory(directory)) return 1;
    const auto record = directory / "best.txt";
    try {
        exercise(record);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::filesystem::remove(record);
    std::filesystem::remove(directory);
    std::cout << "NEAT regression checks passed\n";
}
