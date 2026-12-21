#ifndef PYTHON_HIGHLIGHTER_H
#define PYTHON_HIGHLIGHTER_H

#include "scene/gui/text_edit.h"

class PythonSyntaxHighlighter : public SyntaxHighlighter {
private:
	enum Type {
		NONE,
		REGION,
		DECORATOR,
		SYMBOL,
		NUMBER,
		FUNCTION,
		KEYWORD,
		MEMBER,
		IDENTIFIER,
		TYPE,
	};

	Color font_color;
	Color symbol_color;
	Color function_color;
	Color function_definition_color;
	Color number_color;
	Color member_color;
	Color decorator_color;
	Color type_color;

public:
	static SyntaxHighlighter *create();

	virtual void _update_cache();
	virtual Map<int, TextEdit::HighlighterInfo> _get_line_syntax_highlighting(int p_line);

	virtual String get_name() const;
	virtual List<String> get_supported_languages();
};

#endif // PYTHON_HIGHLIGHTER_H
