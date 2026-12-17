#pragma once

#include <irrKlang.h>
#include <string>

class Audio
{
private:
    irrklang::ISoundEngine* engine = nullptr;

public:
    bool init();

    void playMusic(const std::string& path);
    void playEffect(const std::string& path);

    void shutdown();
};