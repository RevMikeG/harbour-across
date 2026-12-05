#pragma once
#include <string>
std::string linguaTranslate(const std::string &config, const std::string &text);
void linguaResetEngine();

std::string linguaCt2Translate(const std::string &path,const std::string &from,const std::string &to,const std::string &text);
void linguaCt2Reset();
