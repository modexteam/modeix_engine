#pragma once

#if defined(DEBUG) && !defined(_EDITOR)
struct VideoDemoOptions
{
    bool supported = false;
    bool recording = false;
    bool paused = false;
    bool includeEditor = false;
    int fps = 60;
    int quality = 18;
    int encoder = 0;
    int scale = 0;
    int recordKey = 0, pauseKey = 1, stopKey = 2;
    unsigned frames = 0, dropped = 0;
    const char* status = "Ready";
};

extern ENGINE_API VideoDemoOptions g_videoDemo;
#endif
