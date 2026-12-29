#pragma once

namespace GuiLanguage
{
inline bool chinese = true;
inline const char* text(const char* english, const char* chineseText)
{
	return chinese ? chineseText : english;
}
}  // namespace GuiLanguage
