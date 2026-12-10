#pragma once
#include <deque>
#include <filesystem>
#include <string>
#include <vector>
class PlayState;

class MissionArchive
{
  public:
    static std::string save(PlayState &world);
    static void restore(PlayState &world, const std::string &frame);

  private:
    class Stream;
    static void transfer(PlayState &world, Stream &stream);
};

class MissionTimeline
{
    struct Branch
    {
        unsigned parent;
        unsigned fork;
        std::string tip;
    };
    std::deque<std::string> history;
    std::vector<Branch> branches;
    std::filesystem::path directory;
    struct Fork
    {
        unsigned parent, child;
    };
    std::vector<Fork> forks;
    unsigned current = 0, nextFork = 1, activeFork = 0, selectedFork = 0;
    int framesLeft = 0;
    void store(unsigned id);

  public:
    void capture(PlayState &world);
    void rewind();
    void stepBack(PlayState &world);
    void switchBranch(PlayState &world, bool previousFork = false);
    bool reversing() const
    {
        return framesLeft > 0;
    }
    unsigned branchNumber() const
    {
        return current + 1;
    }
};
