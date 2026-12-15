#pragma once
#include <juce_core/juce_core.h>
#include <vector>

namespace vsp
{
// Lock-free single-producer / single-consumer sample FIFO for the spectrum analyser
class AnalyzerFifo
{
public:
    explicit AnalyzerFifo (int capacity = 32768) : fifo (capacity), data ((size_t) capacity, 0.0f) {}

    void push (const float* samples, int n)
    {
        int s1, n1, s2, n2;
        fifo.prepareToWrite (n, s1, n1, s2, n2);
        if (n1 > 0) std::copy (samples, samples + n1, data.begin() + s1);
        if (n2 > 0) std::copy (samples + n1, samples + n1 + n2, data.begin() + s2);
        fifo.finishedWrite (n1 + n2);
    }

    int pull (float* dest, int maxN)
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead (maxN, s1, n1, s2, n2);
        if (n1 > 0) std::copy (data.begin() + s1, data.begin() + s1 + n1, dest);
        if (n2 > 0) std::copy (data.begin() + s2, data.begin() + s2 + n2, dest + n1);
        fifo.finishedRead (n1 + n2);
        return n1 + n2;
    }

    int available() const { return fifo.getNumReady(); }

private:
    juce::AbstractFifo fifo;
    std::vector<float> data;
};
} // namespace vsp
