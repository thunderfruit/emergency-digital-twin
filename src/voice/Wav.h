#pragma once
#include <string>
#include <vector>

// 16-bit mono PCM. writeWav throws if it cannot write.
void writeWav(const std::string& path, const std::vector<float>& samples, int rate);
// Duration of a PCM WAV file; 0 if it cannot be read.
double wavSeconds(const std::string& path);
