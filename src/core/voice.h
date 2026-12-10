// Speech to text for the voice assistant (hold button 1).
// A mock for now: no microphone recording and no service; each call returns the next sample
// sentence. A real service (chosen on the settings page) replaces transcribe() later.
#pragma once

namespace relax {

const char* transcribe();
inline bool voiceIsMock() { return true; }

}  // namespace relax
