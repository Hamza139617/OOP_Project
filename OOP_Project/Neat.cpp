#include "Neat.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>
#include <iomanip>
#include <istream>
#include <ostream>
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
        for (auto& member : genomes) member = imported;
        // Preserve every supplied coefficient in generation one. Each additional
        // founder explores a small sensory connection absent from the profile.
        for (int i = 1; i < Size && imported.genes.size() < 512; ++i) {
            auto& member = genomes[i];
            for (int attempt = 0; attempt < 24; ++attempt) {
                int from = pick(SensorCount), to = FirstOutput + pick(ActionCount);
                if (std::any_of(member.genes.begin(), member.genes.end(),
                    [&](const Connection& g) { return g.from == from && g.to == to; })) continue;
                auto edge = connection(from, to, std::uniform_real_distribution<float>(-.18f, .18f)(random));
                auto pos = std::lower_bound(member.genes.begin(), member.genes.end(), edge.innovation,
                    [](const Connection& g, int marker) { return g.innovation < marker; });
                member.genes.insert(pos, edge);
                break;
            }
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
    // A single connection can change a binary decision. Perturb a small subset
    // of the controller so reproduction can refine a working aim or movement policy.
    for (auto& gene : g.genes) {
        if (!chance(0.12)) continue;
        if (chance(0.025)) gene.weight = std::uniform_real_distribution<float>(-1.5f, 1.5f)(random);
        else gene.weight = std::clamp(gene.weight + std::normal_distribution<float>(0.f, 0.12f)(random), -8.f, 8.f);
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
    lastAverage=std::accumulate(scores.begin(),scores.end(),0.)/Size;
    lastBest=*std::max_element(scores.begin(),scores.end());
    const auto elite = std::max_element(scores.begin(), scores.end()) - scores.begin();
    std::vector<Genome> next{genomes[elite]};
    std::array<int, Size> ranked{};
    std::iota(ranked.begin(), ranked.end(), 0);
    std::stable_sort(ranked.begin(), ranked.end(), [&](int a,int b){return scores[a]>scores[b];});
    for (int i=1;i<3;++i) next.push_back(genomes[ranked[i]]);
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
namespace neat {
void Population::write(std::ostream& out) const {
    out<<std::setprecision(17)<<epoch<<' '<<index<<' '<<nextNode<<' '<<lastAverage<<' '<<lastBest<<'\n'<<random<<'\n';
    for(double score:scores)out<<score<<' ';
    out<<'\n'<<innovations.size()<<'\n';
    for(const auto& [pair,id]:innovations)out<<pair.first<<' '<<pair.second<<' '<<id<<'\n';
    out<<splitNodes.size()<<'\n';
    for(auto [id,node]:splitNodes)out<<id<<' '<<node<<'\n';
    for(const auto& genome:genomes){
        out<<genome.nodes.size()<<' '<<genome.genes.size()<<'\n';
        for(int id:genome.nodes)out<<id<<' ';
        out<<'\n';
        for(const auto& g:genome.genes)out<<g.innovation<<' '<<g.from<<' '<<g.to<<' '<<g.weight<<' '<<g.enabled<<'\n';
    }
}
bool Population::read(std::istream& in) {
    Population p=*this;
    if(!(in>>p.epoch>>p.index>>p.nextNode>>p.lastAverage>>p.lastBest>>p.random) ||
       p.epoch<1||p.index<0||p.index>=Size||p.nextNode<FirstHidden||p.nextNode>10000000)return false;
    for(double& s:p.scores)if(!(in>>s)||!std::isfinite(s))return false;
    int count;
    if(!(in>>count)||count<1||count>1000000)return false;
    p.innovations.clear();
    std::set<int> markers;
    for(int i=0;i<count;++i){
        int from,to,id;
        if(!(in>>from>>to>>id)||id<0||id>=count||!markers.insert(id).second ||
           !p.innovations.emplace(std::make_pair(from,to),id).second)return false;
    }
    p.splitNodes.clear();
    if(!(in>>count)||count<0||count>1000000)return false;
    for(int i=0;i<count;++i){int id,node;if(!(in>>id>>node)||!markers.count(id)||node<FirstHidden||node>=p.nextNode)return false;p.splitNodes[id]=node;}
    for(auto& genome:p.genomes){
        int nodes,genes;
        if(!(in>>nodes>>genes)||nodes<FirstHidden||nodes>128||genes<1||genes>512)return false;
        std::map<int,int> slots;
        genome.nodes.resize(nodes);genome.genes.resize(genes);
        for(int i=0;i<nodes;++i){int& id=genome.nodes[i];if(!(in>>id)||id<0||id>=p.nextNode||(i<FirstOutput&&id!=i)||!slots.emplace(id,i).second)return false;}
        for(int id=FirstOutput;id<FirstHidden;++id)if(!slots.count(id))return false;
        int last=-1;
        for(auto& g:genome.genes){
            if(!(in>>g.innovation>>g.from>>g.to>>g.weight>>g.enabled))return false;
            auto marker=p.innovations.find({g.from,g.to});
            if(marker==p.innovations.end()||marker->second!=g.innovation||g.innovation<=last||
               !slots.count(g.from)||!slots.count(g.to)||slots[g.from]>=slots[g.to]||outputNode(g.from)||
               g.to<FirstOutput||!std::isfinite(g.weight)||std::abs(g.weight)>8)return false;
            last=g.innovation;
        }
    }
    p.classify();
    *this=std::move(p);
    return true;
}
}
