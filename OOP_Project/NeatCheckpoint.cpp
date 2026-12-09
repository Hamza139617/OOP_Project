#include "Neat.h"
#define NOMINMAX
#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <set>

namespace neat {
std::filesystem::path championPath()
{
    wchar_t* location = nullptr;
    std::size_t length = 0;
    _wdupenv_s(&location, &length, L"LOCALAPPDATA");
    std::filesystem::path directory = location ? std::filesystem::path(location) / L"OOP_Project" : L".";
    std::free(location);
    return directory / L"neat-best-v1.txt";
}

std::optional<Champion> loadChampion(const std::filesystem::path& path)
{
    std::error_code sizeError;
    const auto size = std::filesystem::file_size(path, sizeError);
    if (sizeError || size > 65536) return {};
    std::ifstream file(path);
    file.imbue(std::locale::classic());
    std::string format;
    Champion best{};
    int nodeCount, geneCount;
    if (!(file >> format >> best.fitness >> nodeCount >> geneCount) || format != "OOP_NEAT_V1"
        || !std::isfinite(best.fitness) || best.fitness < 0 || best.fitness > 1e9 || nodeCount < SensorCount + 1 + ActionCount
        || nodeCount > 96 || geneCount < 1 || geneCount > 512) return {};

    std::map<int, int> slots;
    for (int i = 0; i < nodeCount; ++i) {
        int id;
        if (!(file >> id) || id < 0 || (i <= SensorCount && id != i)
            || !slots.emplace(id, i).second) return {};
        best.genome.nodes.push_back(id);
    }
    for (int i = 0; i < ActionCount; ++i)
        if (!slots.count(SensorCount + 1 + i)) return {};

    int lastInnovation = -1;
    std::set<std::pair<int, int>> endpoints;
    for (int i = 0; i < geneCount; ++i) {
        Connection gene{};
        if (!(file >> gene.innovation >> gene.from >> gene.to >> gene.weight >> gene.enabled)
            || gene.innovation <= lastInnovation || !std::isfinite(gene.weight) || std::abs(gene.weight) > 8.f
            || !slots.count(gene.from) || !slots.count(gene.to) || slots.at(gene.from) >= slots.at(gene.to)
            || (gene.from > SensorCount && gene.from <= SensorCount + ActionCount) || gene.to <= SensorCount
            || !endpoints.emplace(gene.from, gene.to).second) return {};
        best.genome.genes.push_back(gene);
        lastInnovation = gene.innovation;
    }
    file >> std::ws;
    if (!file.eof()) return {};
    return best;
}

bool saveChampion(const std::filesystem::path& path, Champion& best)
{
    std::error_code error;
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), error);
    if (error) return false;

    // The OS releases this exclusive handle even if the game is interrupted mid-save.
    const std::filesystem::path lock = path.wstring() + L".lock";
    HANDLE handle = CreateFileW(lock.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
        FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return false;
    struct Close { HANDLE value; ~Close() { CloseHandle(value); } } guard{handle};

    if (auto disk = loadChampion(path); disk && disk->fitness >= best.fitness) {
        best = std::move(*disk);
        return true;
    }
    const std::filesystem::path temporary = path.wstring() + L".tmp";
    std::ofstream file(temporary, std::ios::trunc);
    file.imbue(std::locale::classic());
    file << std::setprecision(std::numeric_limits<double>::max_digits10)
         << "OOP_NEAT_V1 " << best.fitness << ' ' << best.genome.nodes.size() << ' ' << best.genome.genes.size() << '\n';
    for (int id : best.genome.nodes) file << id << ' ';
    file << '\n';
    for (const auto& g : best.genome.genes)
        file << g.innovation << ' ' << g.from << ' ' << g.to << ' ' << g.weight << ' ' << g.enabled << '\n';
    file.close();
    if (file && MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    std::filesystem::remove(temporary, error);
    return false;
}
}
