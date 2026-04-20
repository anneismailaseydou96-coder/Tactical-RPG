// ============================================================================
// LOGCAPTURE.H — Redirige std::cout vers le journal UI
// ============================================================================
// La logique ecrit dans cout. Ce systeme capture les messages pour
// les afficher dans le panneau lateral du renderer.
// ============================================================================

#pragma once
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

class LogCapture {
    std::stringstream buffer;
    std::streambuf* originalBuf;
    std::vector<std::string> logLines;
public:
    LogCapture() : originalBuf(nullptr) {}

    void beginCapture() {
        buffer.str(""); buffer.clear();
        originalBuf = std::cout.rdbuf(buffer.rdbuf());
    }

    void endCapture() {
        if (originalBuf) { std::cout.rdbuf(originalBuf); originalBuf = nullptr; }
        std::istringstream stream(buffer.str());
        std::string line;
        while (std::getline(stream, line))
            if (!line.empty() && line.find("====")==std::string::npos)
                logLines.push_back(line);
        if (logLines.size() > 100)
            logLines.erase(logLines.begin(), logLines.begin()+(logLines.size()-100));
    }

    const std::vector<std::string>& getLog() const { return logLines; }
    void clear() { logLines.clear(); }
};