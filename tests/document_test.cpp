/*
 * Copyright 2026 12akakor. All rights reserved.
 * Distributed under the terms of the MIT license.
 */

#include "MarkdownCore.h"
#include "document_cases.h"

#include <stdio.h>
#include <string.h>

#include <string>

static int sFailures = 0;

static std::string
Show(const std::string& text)
{
	std::string out;
	for (char c : text) {
		switch (c) {
			case '\n':
				out += "\\n";
				break;
			case '\r':
				out += "\\r";
				break;
			case '\t':
				out += "\\t";
				break;
			default:
				out.push_back(c);
				break;
		}
	}
	return out;
}

static void
Check(bool condition, const std::string& name, const char* what)
{
	if (condition)
		return;
	sFailures++;
	fprintf(stderr, "FAIL: %s: %s\n", name.c_str(), what);
}

static void
CheckEqual(const std::string& actual, const std::string& expected,
	const std::string& name, const char* what)
{
	if (actual == expected)
		return;

	size_t position = 0;
	while (position < actual.size() && position < expected.size()
		&& actual[position] == expected[position]) {
		position++;
	}

	size_t start = position > 30 ? position - 30 : 0;
	size_t actualEnd = position + 60 < actual.size() ? position + 60
		: actual.size();
	size_t expectedEnd = position + 60 < expected.size() ? position + 60
		: expected.size();

	sFailures++;
	fprintf(stderr,
		"FAIL: %s: %s (first difference at byte %zu)\n"
		"  expected: \"%s\"\n  actual:   \"%s\"\n",
		name.c_str(), what, position,
		Show(expected.substr(start, expectedEnd - start)).c_str(),
		Show(actual.substr(start, actualEnd - start)).c_str());
}

static bool
ReadFile(const std::string& path, std::string& data)
{
	FILE* file = fopen(path.c_str(), "rb");
	if (file == NULL)
		return false;

	char buffer[4096];
	size_t count;
	while ((count = fread(buffer, 1, sizeof(buffer), file)) > 0)
		data.append(buffer, count);

	bool ok = ferror(file) == 0;
	fclose(file);
	return ok;
}

int
main()
{
	for (const char* testCase : kDocumentCases) {
		std::string name(testCase);
		std::string base = "tests/documents/" + name;

		std::string markdown;
		std::string expectedText;
		std::string expectedHtml;
		if (!ReadFile(base + ".md", markdown)) {
			Check(false, name, "read Markdown input");
			continue;
		}
		if (!ReadFile(base + ".txt", expectedText)) {
			Check(false, name, "read expected text output");
			continue;
		}
		if (!ReadFile(base + ".html", expectedHtml)) {
			Check(false, name, "read expected HTML output");
			continue;
		}

		MarkdownCore::Document document;
		Check(MarkdownCore::Render(markdown.data(), markdown.size(),
			document), name, "Markdown to text succeeds");
		CheckEqual(document.text, expectedText, name, "text output matches");

		std::string html;
		Check(MarkdownCore::RenderHtml(markdown.data(), markdown.size(),
			html), name, "Markdown to HTML succeeds");
		CheckEqual(html, expectedHtml, name, "HTML output matches");
	}

	if (sFailures == 0) {
		printf("document_test: all documents checked and verified\n");
		return 0;
	}

	fprintf(stderr, "document_test: %d check(s) failed\n", sFailures);
	return 1;
}
