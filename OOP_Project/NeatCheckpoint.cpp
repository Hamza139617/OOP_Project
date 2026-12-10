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
    return directory / L"neat-best-v4.txt";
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
    if (!(file >> format >> best.fitness >> nodeCount >> geneCount)) return {};
    const bool legacy=format=="OOP_NEAT_V1";
    const bool previous = format=="OOP_NEAT_V2";
    const bool v3=format=="OOP_NEAT_V3";
    const int sensorCount=legacy?14:previous?21:v3?27:int(SensorCount);
    const int actionCount=legacy?6:previous?11:int(ActionCount);
    if ((!legacy && !previous && !v3 && format != "OOP_NEAT_V4")
        || !std::isfinite(best.fitness) || best.fitness < 0 || best.fitness > 1e9 || nodeCount < sensorCount + 1 + actionCount
        || nodeCount > 128 || geneCount < 1 || geneCount > 512) return {};

    std::map<int, int> slots;
    for (int i = 0; i < nodeCount; ++i) {
        int id;
        if (!(file >> id) || id < 0 || id > 10000000 || (i <= sensorCount && id != i)
            || !slots.emplace(id, i).second) return {};
        best.genome.nodes.push_back(id);
    }
    for (int i = 0; i < actionCount; ++i)
        if (!slots.count(sensorCount + 1 + i)) return {};

    int lastInnovation = -1;
    std::set<std::pair<int, int>> endpoints;
    for (int i = 0; i < geneCount; ++i) {
        Connection gene{};
        if (!(file >> gene.innovation >> gene.from >> gene.to >> gene.weight >> gene.enabled)
            || gene.innovation <= lastInnovation || !std::isfinite(gene.weight) || std::abs(gene.weight) > 8.f
            || !slots.count(gene.from) || !slots.count(gene.to) || slots.at(gene.from) >= slots.at(gene.to)
            || (gene.from > sensorCount && gene.from <= sensorCount + actionCount) || gene.to <= sensorCount
            || !endpoints.emplace(gene.from, gene.to).second) return {};
        best.genome.genes.push_back(gene);
        lastInnovation = gene.innovation;
    }
    file >> std::ws;
    if (!file.eof()) return {};
    if(legacy || previous || v3) {
        if(nodeCount+SensorCount-sensorCount+ActionCount-actionCount>128)return {};
        auto remap=[&](int id){if(id<sensorCount)return id;
            if(id<=sensorCount+actionCount)return id+int(SensorCount)-sensorCount;
            return id+int(SensorCount)-sensorCount+int(ActionCount)-actionCount;};
        for(auto& id:best.genome.nodes)id=remap(id);
        for(auto& gene:best.genome.genes){gene.from=remap(gene.from);gene.to=remap(gene.to);}
        for(int i=sensorCount;i<SensorCount;++i)best.genome.nodes.insert(best.genome.nodes.begin()+i,i);
        for(int i=actionCount;i<ActionCount;++i)best.genome.nodes.push_back(SensorCount+1+i);
        best.fitness=0; // The expanded actuators are evaluated on the new curriculum.
    }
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
         << "OOP_NEAT_V4 " << best.fitness << ' ' << best.genome.nodes.size() << ' ' << best.genome.genes.size() << '\n';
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
