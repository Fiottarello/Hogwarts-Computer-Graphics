#include "Audio.h"
#include <iostream>

bool Audio::init()
{
    if (engine)
        return true;

    engine = irrklang::createIrrKlangDevice();

    if (!engine)
    {
        std::cerr << "Errore inizializzazione audio" << std::endl;
        return false;
    }

    std::cout << "Audio inizializzato correttamente" << std::endl;

    return true;
}

void Audio::playMusic(const std::string& path)
{
    if (engine)
    {
        irrklang::ISound* music =
            engine->play2D(path.c_str(), true, false, true);

        if (music)
        {
            music->setVolume(0.3f);
            music->drop();
        }
        else
        {
            std::cerr << "Errore caricamento audio: "
                      << path << std::endl;
        }
    }
}

void Audio::playEffect(const std::string& path)
{
    if (engine)
    {
        engine->play2D(path.c_str(), false);
    }
}

void Audio::shutdown()
{
    if (engine)
    {
        engine->stopAllSounds();
        engine->drop();
        engine = nullptr;
    }
}