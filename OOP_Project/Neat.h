#pragma once
#include <array>
#include <iosfwd>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <random>
#include <vector>

namespace neat {
enum Sensor { Health, Grounded, VerticalSpeed, Facing, Position, TerrainLeft, TerrainRight,
    EnemyPresent, EnemyX, EnemyY, ShotPresent, ShotX, ShotY, VehicleNearby, Mounted, Ammo, Grenades, SupplyNearby, Underwater, Injury, Lives, TargetBearing, TargetSide, ObjectiveX, BlastTarget, CloseTarget, Obstructed, OpponentVX, OpponentVY, AirborneTarget, SensorCount };
enum Action { Move, Jump, Shoot, Melee, UseVehicle, Descend, Aim, Throw, Cycle, Special, Collect, Turn, ActionCount };
using Inputs = std::array<float, SensorCount>;
using Outputs = std::array<float, ActionCount>;

struct Connection {
    int innovation, from, to;
    float weight;
    bool enabled;
};

struct Genome {
    // Input IDs come first, followed by the bias. The remaining nodes are in feed-forward order.
    std::vector<int> nodes;
    std::vector<Connection> genes;
};

class Network {
public:
    explicit Network(const Genome& genome);
    Outputs activate(const Inputs& inputs);
private:
    struct Edge { int destination; float weight; };
    std::vector<std::vector<Edge>> outgoing;
    std::vector<float> values;
    std::array<int, ActionCount> outputs{};
};

class Population {
public:
    static constexpr int Size = 24;
    explicit Population(std::uint32_t seed, const Genome* founder = nullptr);
    const Genome& candidate() const { return genomes[index]; }
    int candidateNumber() const { return index + 1; }
    int generation() const { return epoch; }
    int speciesCount() const { return static_cast<int>(species.size()); }
    void finish(double fitness);
    void write(std::ostream&) const;
    bool read(std::istream&);
    double lastAverage=0, lastBest=0;
private:
    void classify();
    void reproduce();
    void mutate(Genome& genome);
    Connection connection(int from, int to, float weight);
    Genome cross(int first, int second);
    bool chance(double probability);
    int pick(int count);

    std::mt19937 random;
    std::map<std::pair<int, int>, int> innovations;
    std::map<int, int> splitNodes;
    int nextNode = SensorCount + 1 + ActionCount;
    std::vector<Genome> genomes;
    std::vector<std::vector<int>> species;
    std::array<double, Size> scores{};
    int index = 0;
    int epoch = 1;
};

struct Champion { double fitness; Genome genome; };
std::filesystem::path championPath();
std::optional<Champion> loadChampion(const std::filesystem::path& path);
// Rechecks the record before replacing it. A stronger concurrent save wins.
bool saveChampion(const std::filesystem::path& path, Champion& best);
}
