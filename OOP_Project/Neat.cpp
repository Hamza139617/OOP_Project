#include "Neat.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <unordered_map>

namespace neat {
namespace {
constexpr int FirstOutput = SensorCount + 1;
constexpr int FirstHidden = FirstOutput + ActionCount;
bool outputNode(int id) { return id >= FirstOutput && id < FirstHidden; }

double distance(const Genome& a, const Genome& b)
{
    std::size_t i = 0, j = 0, matches = 0;
    double difference = 0;
    while (i < a.genes.size() && j < b.genes.size()) {
        const auto& x = a.genes[i];
        const auto& y = b.genes[j];
        if (x.innovation < y.innovation) ++i;
        else if (y.innovation < x.innovation) ++j;
        else {
            difference += std::abs(x.weight - y.weight);
            ++matches;
            ++i;
            ++j;
        }
    }
    const auto unmatched = a.genes.size() + b.genes.size() - 2 * matches;
    // Equal coefficients for disjoint and excess genes.
    return double(unmatched) / std::max(a.genes.size(), b.genes.size())
        + 0.45 * difference / std::max<std::size_t>(matches, 1);
}
}

Network::Network(const Genome& genome) : outgoing(genome.nodes.size()), values(genome.nodes.size())
{
    std::unordered_map<int, int> slots;
    for (int i = 0; i < static_cast<int>(genome.nodes.size()); ++i) {
        int id = genome.nodes[i];
        slots.emplace(id, i);
        if (outputNode(id)) outputs[id - FirstOutput] = i;
    }
    for (const auto& gene : genome.genes)
        if (gene.enabled) outgoing[slots.at(gene.from)].push_back({slots.at(gene.to), gene.weight});
}

Outputs Network::activate(const Inputs& inputs)
{
    std::fill(values.begin(), values.end(), 0.f);
    std::copy(inputs.begin(), inputs.end(), values.begin());
    values[SensorCount] = 1;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i >= FirstOutput) values[i] = std::tanh(values[i]);
        for (const auto& edge : outgoing[i]) values[edge.destination] += values[i] * edge.weight;
    }
    Outputs result{};
    for (int i = 0; i < ActionCount; ++i) result[i] = values[outputs[i]];
    return result;
}

int Population::pick(int count) { return std::uniform_int_distribution<int>(0, count - 1)(random); }
bool Population::chance(double probability) { return std::bernoulli_distribution(probability)(random); }

Connection Population::connection(int from, int to, float weight)
{
    const auto found = innovations.try_emplace({from, to}, static_cast<int>(innovations.size()));
    return {found.first->second, from, to, weight, true};
}

Population::Population(std::uint32_t seed, const Genome* founder) : random(seed), genomes(Size)
{
    // Minimal networks start with no hidden nodes. Every actuator has a bias and a sensory link.
    for (auto& genome : genomes) {
        genome.nodes.resize(FirstHidden);
        std::iota(genome.nodes.begin(), genome.nodes.end(), 0);
        for (int action = 0; action < ActionCount; ++action) {
            const int out = FirstOutput + action;
            auto weight = [&] { return std::uniform_real_distribution<float>(-1.5f, 1.5f)(random); };
            genome.genes.push_back(connection(SensorCount, out, weight()));
            genome.genes.push_back(connection(pick(SensorCount), out, weight()));
        }
        std::sort(genome.genes.begin(), genome.genes.end(), [](auto& a, auto& b) { return a.innovation < b.innovation; });
    }
    if (founder) {
        // Import the saved topology into this population's innovation registry. Leave room
        // for independent founders so a previous local optimum does not fill the population.
        Genome imported;
        std::map<int, int> ids;
        for (int old : founder->nodes) {
            const int id = old < FirstHidden ? old : nextNode++;
            ids.emplace(old, id);
            imported.nodes.push_back(id);
        }
        for (const auto& previous : founder->genes) {
            auto link = connection(ids.at(previous.from), ids.at(previous.to), previous.weight);
            link.enabled = previous.enabled;
            imported.genes.push_back(link);
        }
        // Recover recorded split paths where both component innovations are still present.
        for (std::size_t i = 1; i < founder->genes.size(); ++i) {
            const auto& left = founder->genes[i - 1];
            const auto& right = founder->genes[i];
            if (left.to < FirstHidden || left.to != right.from || right.innovation - left.innovation != 1) continue;
            const auto parent = std::find_if(imported.genes.begin(), imported.genes.end(), [&](const auto& g) {
                return g.from == ids.at(left.from) && g.to == ids.at(right.to);
            });
            if (parent != imported.genes.end()) splitNodes.try_emplace(parent->innovation, ids.at(left.to));
        }
        std::sort(imported.genes.begin(), imported.genes.end(), [](auto& a, auto& b) { return a.innovation < b.innovation; });
        genomes.back() = imported;
        for (int i = Size * 3 / 4; i < Size - 1; ++i) {
            genomes[i] = imported;
            mutate(genomes[i]);
        }
    }
    classify();
}

void Population::classify()
{
    species.clear();
    for (int i = 0; i < Size; ++i) {
        auto group = std::find_if(species.begin(), species.end(), [&](const auto& members) {
            return distance(genomes[i], genomes[members.front()]) < 1.38;
        });
        if (group == species.end()) species.push_back({i});
        else group->push_back(i);
    }
}

Genome Population::cross(int first, int second)
{
    if (scores[second] > scores[first] || (scores[second] == scores[first] && chance(0.5)))
        std::swap(first, second);
    Genome child = genomes[first];
    const auto& other = genomes[second].genes;
    auto it = other.begin();
    for (auto& gene : child.genes) {
        while (it != other.end() && it->innovation < gene.innovation) ++it;
        if (it == other.end() || it->innovation != gene.innovation) continue;
        if (chance(0.5)) gene.weight = it->weight;
        if (!gene.enabled || !it->enabled) gene.enabled = chance(0.25);
    }
    return child;
}

void Population::mutate(Genome& g)
{
    for (auto& gene : g.genes) {
        if (!chance(0.8)) continue;
        if (chance(0.1)) gene.weight = std::uniform_real_distribution<float>(-2.f, 2.f)(random);
        else gene.weight = std::clamp(gene.weight + std::normal_distribution<float>(0.f, 0.35f)(random), -8.f, 8.f);
    }
    const int count = static_cast<int>(g.nodes.size());
    if (chance(0.23) && g.genes.size() < 510) {
        for (int attempt = 0; attempt < 24; ++attempt) {
            const int source = pick(count - 1);
            const int target = source + 1 + pick(count - source - 1);
            const int from = g.nodes[source], to = g.nodes[target];
            if (outputNode(from) || to < FirstOutput) continue;
            auto existing = std::find_if(g.genes.begin(), g.genes.end(), [&](const auto& link) {
                return link.from == from && link.to == to;
            });
            if (existing == g.genes.end()) {
                g.genes.push_back(connection(from, to, std::uniform_real_distribution<float>(-1.f, 1.f)(random)));
                break;
            }
            if (!existing->enabled) { existing->enabled = true; break; }
        }
    }
    if (chance(0.12) && count < 96 && g.genes.size() <= 510) {
        auto& parent = g.genes[pick(static_cast<int>(g.genes.size()))];
        if (parent.enabled) {
            auto inserted = splitNodes.try_emplace(parent.innovation, nextNode);
            if (inserted.second) ++nextNode;
            const int hidden = inserted.first->second;
            if (std::find(g.nodes.begin(), g.nodes.end(), hidden) == g.nodes.end()) {
                const Connection old = parent;
                parent.enabled = false;
                g.nodes.insert(std::find(g.nodes.begin(), g.nodes.end(), old.to), hidden);
                g.genes.push_back(connection(old.from, hidden, 1.f));
                g.genes.push_back(connection(hidden, old.to, old.weight));
            }
        }
    }
    std::sort(g.genes.begin(), g.genes.end(), [](auto& a, auto& b) { return a.innovation < b.innovation; });
}

void Population::reproduce()
{
    const auto elite = std::max_element(scores.begin(), scores.end()) - scores.begin();
    std::vector<Genome> next{genomes[elite]};
    std::vector<double> sharedFitness;
    const double minimum = *std::min_element(scores.begin(), scores.end());
    for (auto& group : species) {
        double sum = 0;
        for (int member : group) sum += scores[member] - minimum + 1;
        sharedFitness.push_back(sum / group.size());
        std::stable_sort(group.begin(), group.end(), [&](int a, int b) { return scores[a] > scores[b]; });
    }
    std::discrete_distribution<int> chooseSpecies(sharedFitness.begin(), sharedFitness.end());
    while (next.size() < Size) {
        const auto& group = species[chooseSpecies(random)];
        const int survivors = (static_cast<int>(group.size()) + 1) / 2;
        const int first = group[pick(survivors)];
        Genome child = chance(0.75) ? cross(first, group[pick(survivors)]) : genomes[first];
        mutate(child);
        next.push_back(std::move(child));
    }
    genomes = std::move(next);
    ++epoch;
    index = 0;
    classify();
}

void Population::finish(double fitness)
{
    scores[index++] = fitness;
    if (index == Size) reproduce();
}
}
