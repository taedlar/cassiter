#pragma once
#include <string>

std::string script(const std::string& method, int key);
void sendText(int slot, const std::string& text);
void join(int slot);
void leave(int slot);
void command(int slot, std::string line);
void state(int slot, const std::string& data);
