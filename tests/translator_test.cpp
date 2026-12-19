/*
 * Copyright 2026 12akakor. All rights reserved.
 * Distributed under the terms of the MIT license.
 */

#include <Application.h>
#include <ByteOrder.h>
#include <DataIO.h>
#include <Font.h>
#include <TextView.h>
#include <TranslationDefs.h>
#include <TranslationUtils.h>
#include <TranslatorFormats.h>
#include <TranslatorRoster.h>
#include <View.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

static const uint32 kMarkdownFormat = 'MDWN';
static const uint32 kHtmlFormat = 'HTML';

static int sFailures = 0;

static void
Check(bool condition, const char* what)
{
	if (condition)
		return;
	sFailures++;
	fprintf(stderr, "FAIL: %s\n", what);
}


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
CheckText(const std::string& actual, const std::string& expected,
	const char* what)
{
	if (actual == expected)
		return;
	sFailures++;
	fprintf(stderr, "FAIL: %s\n  expected: \"%s\"\n  actual:   \"%s\"\n", what,
		Show(expected).c_str(), Show(actual).c_str());
}


static void
Fill(BMallocIO& io, const std::string& text)
{
	if (!text.empty())
		io.Write(text.data(), text.size());
	io.Seek(0, SEEK_SET);
}


static uint32
ReadBE32(const uint8_t* bytes)
{
	return (static_cast<uint32>(bytes[0]) << 24)
		| (static_cast<uint32>(bytes[1]) << 16)
		| (static_cast<uint32>(bytes[2]) << 8)
		| static_cast<uint32>(bytes[3]);
}


static const text_run*
RunAt(const text_run_array* runs, int32 offset)
{
	const text_run* found = NULL;
	for (int32 i = 0; i < runs->count; i++) {
		if (runs->runs[i].offset > offset)
			break;
		found = &runs->runs[i];
	}
	return found;
}


static void
CheckRunFace(const text_run_array* runs, const std::string& text,
	const char* needle, uint16 face, const char* what)
{
	size_t offset = text.find(needle);
	if (offset == std::string::npos) {
		sFailures++;
		fprintf(stderr, "FAIL: %s (\"%s\" not in text)\n", what, needle);
		return;
	}
	const text_run* run = RunAt(runs, static_cast<int32>(offset));
	if (run == NULL) {
		Check(false, what);
		return;
	}
	Check((run->font.Face() & face) != 0, what);
}


static std::string
DirectoryOf(const char* path)
{
	std::string directory(path);
	size_t slash = directory.find_last_of('/');
	if (slash == std::string::npos)
		return ".";
	if (slash == 0)
		return "/";
	return directory.substr(0, slash);
}


static void
TestRoster(BTranslatorRoster& roster, const char* path)
{
	// AddTranslators() takes a directory, not the add-on file itself.
	std::string directory = DirectoryOf(path);
	status_t status = roster.AddTranslators(directory.c_str());
	Check(status == B_OK, "AddTranslators(directory) succeeds");
	if (status != B_OK)
		return;

	translator_id* ids = NULL;
	int32 count = 0;
	status = roster.GetAllTranslators(&ids, &count);
	Check(status == B_OK, "GetAllTranslators succeeds");
	if (count != 1 || ids == NULL) {
		fprintf(stderr, "debug: dir=%s status=%d count=%d\n",
			directory.c_str(), (int)status, (int)count);
		for (int32 i = 0; ids != NULL && i < count; i++) {
			const char* debugName = NULL;
			const char* debugInfoText = NULL;
			int32 debugVersion = 0;
			roster.GetTranslatorInfo(ids[i], &debugName, &debugInfoText,
				&debugVersion);
			fprintf(stderr, "debug: id=%lu name=%s info=%s\n",
				(unsigned long)ids[i],
				debugName != NULL ? debugName : "(null)",
				debugInfoText != NULL ? debugInfoText : "(null)");
		}
	}
	Check(count == 1 && ids != NULL, "one translator in the add-on");
	if (status != B_OK || count != 1 || ids == NULL) {
		delete[] ids;
		return;
	}
	translator_id id = ids[0];
	delete[] ids;

	const char* name = NULL;
	const char* info = NULL;
	int32 version = 0;
	status = roster.GetTranslatorInfo(id, &name, &info, &version);
	Check(status == B_OK, "GetTranslatorInfo succeeds");
	Check(name != NULL && strcmp(name, "Markdown documents") == 0,
		"translator name");
	Check(info != NULL && strstr(info, "Markdown translator") != NULL,
		"translator info");
	Check(version == B_TRANSLATION_MAKE_VERSION(0, 1, 0),
		"translator version");

	const translation_format* formats = NULL;
	int32 formatCount = 0;
	status = roster.GetInputFormats(id, &formats, &formatCount);
	Check(status == B_OK && formatCount == 1 && formats != NULL,
		"one input format");
	if (formatCount == 1 && formats != NULL) {
		Check(formats[0].type == kMarkdownFormat, "input type MDWN");
		Check(strcmp(formats[0].MIME, "text/markdown") == 0,
			"input MIME text/markdown");
	}

	formats = NULL;
	formatCount = 0;
	status = roster.GetOutputFormats(id, &formats, &formatCount);
	Check(status == B_OK && formatCount == 3 && formats != NULL,
		"three output formats");
	if (formatCount == 3 && formats != NULL) {
		bool hasStyled = false;
		bool hasText = false;
		bool hasHtml = false;
		for (int32 i = 0; i < formatCount; i++) {
			if (formats[i].type == B_STYLED_TEXT_FORMAT)
				hasStyled = true;
			if (formats[i].type == B_TRANSLATOR_TEXT)
				hasText = true;
			if (formats[i].type == kHtmlFormat)
				hasHtml = true;
		}
		Check(hasStyled && hasText && hasHtml,
			"STXT, TEXT and HTML output formats");
	}

	BView* view = NULL;
	BRect extent(0, 0, 0, 0);
	status = roster.MakeConfigurationView(id, NULL, &view, &extent);
	Check(status == B_OK && view != NULL, "MakeConfigurationView succeeds");
	if (view != NULL) {
		Check(extent.Width() > 0 && extent.Height() > 0,
			"configuration view has a size");
		delete view;
	}

	const char* markdown =
		"# Title\n\n"
		"Hello **bold** and *italic*.\n\n"
		"- one\n- two\n";
	const std::string bullet = "\xE2\x80\xA2 ";
	const std::string expected = "Title\n\nHello bold and italic.\n\n"
		+ bullet + "one\n" + bullet + "two\n";
	BMallocIO markdownInput;
	Fill(markdownInput, markdown);

	translator_info info2;
	status = roster.Identify(&markdownInput, NULL, &info2, 0, NULL, 0);
	Check(status == B_OK, "Identify detects Markdown");
	Check(info2.type == kMarkdownFormat
		&& strcmp(info2.MIME, "text/markdown") == 0,
		"Identify reports Markdown");
	Check(info2.translator == id, "Identify reports translator id");

	const char* plain = "Just some plain prose.\nNothing to see here.\n";
	BMallocIO plainInput;
	Fill(plainInput, plain);
	translator_info plainInfo;
	status = roster.Identify(&plainInput, NULL, &plainInfo, 0, NULL, 0);
	Check(status != B_OK, "Identify rejects plain prose without a hint");

	plainInput.Seek(0, SEEK_SET);
	status = roster.Identify(&plainInput, NULL, &plainInfo, 0, "text/markdown",
		0);
	Check(status == B_OK, "Identify accepts a MIME hint");
	if (status == B_OK) {
		BMallocIO hintedOutput;
		status = roster.Translate(&plainInput, &plainInfo, NULL, &hintedOutput,
			B_TRANSLATOR_TEXT);
		Check(status == B_OK, "Translate hinted plain text");
		std::string hintedText(
			static_cast<const char*>(hintedOutput.Buffer()),
			hintedOutput.BufferLength());
		CheckText(hintedText,
			"Just some plain prose. Nothing to see here.\n",
			"hinted input rendered as Markdown");
	}

	markdownInput.Seek(0, SEEK_SET);
	translator_info unsupportedInfo;
	status = roster.Identify(&markdownInput, NULL, &unsupportedInfo, 0, NULL,
		'PNG ');
	Check(status != B_OK, "Identify rejects unsupported output type");

	// Styled text (STXT) translation and binary format checks.
	markdownInput.Seek(0, SEEK_SET);
	BMallocIO styledOutput;
	status = roster.Translate(&markdownInput, &info2, NULL, &styledOutput,
		B_STYLED_TEXT_FORMAT);
	Check(status == B_OK, "Translate to STXT succeeds");

	const uint8_t* bytes
		= static_cast<const uint8_t*>(styledOutput.Buffer());
	size_t length = styledOutput.BufferLength();
	Check(length >= 32, "STXT output has both headers");
	if (length >= 32) {
		Check(ReadBE32(bytes) == 'STXT', "STXT magic");
		Check(ReadBE32(bytes + 4) == sizeof(TranslatorStyledTextStreamHeader),
			"STXT header size");
		Check(ReadBE32(bytes + 8) == 0, "STXT data size");
		Check(ReadBE32(bytes + 12) == 100, "STXT version");
		Check(ReadBE32(bytes + 16) == 'TEXT', "TEXT magic");
		Check(ReadBE32(bytes + 20) == sizeof(TranslatorStyledTextTextHeader),
			"TEXT header size");
		uint32 textSize = ReadBE32(bytes + 24);
		Check(ReadBE32(bytes + 28) == B_UNICODE_UTF8, "TEXT charset UTF-8");
		Check(length >= 32 + textSize, "STXT contains the full text");
		if (length >= 32 + textSize) {
			std::string text(
				reinterpret_cast<const char*>(bytes + 32), textSize);
			CheckText(text, expected, "STXT text");

			size_t styleOffset = 32 + textSize;
			Check(length >= styleOffset
				+ sizeof(TranslatorStyledTextStyleHeader),
				"STXT has a STYL record");
			if (length >= styleOffset
				+ sizeof(TranslatorStyledTextStyleHeader)) {
				Check(ReadBE32(bytes + styleOffset) == 'STYL', "STYL magic");
				Check(ReadBE32(bytes + styleOffset + 4)
					== sizeof(TranslatorStyledTextStyleHeader),
					"STYL header size");
				uint32 styleSize = ReadBE32(bytes + styleOffset + 8);
				Check(ReadBE32(bytes + styleOffset + 12) == 0,
					"STYL apply offset");
				Check(ReadBE32(bytes + styleOffset + 16) == textSize,
					"STYL apply length");
				Check(length == styleOffset
					+ sizeof(TranslatorStyledTextStyleHeader) + styleSize,
					"STYL record fills the rest of the stream");

				int32 runArraySize = 0;
				text_run_array* runs = BTextView::UnflattenRunArray(
					bytes + styleOffset
						+ sizeof(TranslatorStyledTextStyleHeader),
					&runArraySize);
				Check(runs != NULL, "UnflattenRunArray accepts STYL data");
				if (runs != NULL) {
					Check(runs->count > 0 && runs->runs[0].offset == 0,
						"first text run starts at offset 0");
					if (runs->count > 0) {
						Check((runs->runs[0].font.Face() & B_BOLD_FACE) != 0,
							"heading run is bold");
						Check(be_plain_font != NULL
							&& runs->runs[0].font.Size()
								> be_plain_font->Size() * 1.5f,
							"heading run is larger than body text");
					}
					CheckRunFace(runs, text, "bold", B_BOLD_FACE,
						"bold run carries B_BOLD_FACE");
					CheckRunFace(runs, text, "italic", B_ITALIC_FACE,
						"italic run carries B_ITALIC_FACE");
					BTextView::FreeRunArray(runs);
				}
			}
		}
	}

	// Plain text translation.
	BMallocIO plainInput2;
	Fill(plainInput2, markdown);
	BMallocIO plainOutput;
	status = roster.Translate(&plainInput2, &info2, NULL, &plainOutput,
		B_TRANSLATOR_TEXT);
	Check(status == B_OK, "Translate to plain text succeeds");
	std::string plainText(static_cast<const char*>(plainOutput.Buffer()),
		plainOutput.BufferLength());
	CheckText(plainText, expected, "plain text output");

	// HTML translation.
	BMallocIO htmlInput;
	Fill(htmlInput, markdown);
	BMallocIO htmlOutput;
	status = roster.Translate(&htmlInput, &info2, NULL, &htmlOutput,
		kHtmlFormat);
	Check(status == B_OK, "Translate to HTML succeeds");
	std::string html(static_cast<const char*>(htmlOutput.Buffer()),
		htmlOutput.BufferLength());
	Check(html.find("<!DOCTYPE html>") != std::string::npos,
		"HTML has a doctype");
	Check(html.find("<h1>Title</h1>") != std::string::npos,
		"HTML has the heading");
	Check(html.find("<strong>bold</strong>") != std::string::npos,
		"HTML has strong text");
	Check(html.find("<em>italic</em>") != std::string::npos,
		"HTML has emphasis");

	// Empty input with an explicit hint only produces headers.
	BMallocIO emptyInput;
	translator_info emptyInfo;
	status = roster.Identify(&emptyInput, NULL, &emptyInfo, 0, "text/markdown",
		0);
	Check(status == B_OK, "Identify accepts empty hinted input");
	if (status == B_OK) {
		emptyInput.Seek(0, SEEK_SET);
		BMallocIO emptyOutput;
		status = roster.Translate(&emptyInput, &emptyInfo, NULL, &emptyOutput,
			B_STYLED_TEXT_FORMAT);
		Check(status == B_OK, "Translate empty input to STXT succeeds");
		Check(emptyOutput.BufferLength()
			== sizeof(TranslatorStyledTextStreamHeader)
				+ sizeof(TranslatorStyledTextTextHeader),
			"empty STXT has no STYL record");
		const uint8_t* emptyBytes
			= static_cast<const uint8_t*>(emptyOutput.Buffer());
		if (emptyOutput.BufferLength() >= 32) {
			Check(ReadBE32(emptyBytes) == 'STXT', "empty STXT magic");
			Check(ReadBE32(emptyBytes + 16) == 'TEXT', "empty TEXT magic");
			Check(ReadBE32(emptyBytes + 24) == 0, "empty TEXT data size");
		}
	}

	// StyledEdit path: load STXT back into a BTextView through the roster.
	BMallocIO styledEditInput;
	Fill(styledEditInput, markdown);
	BTextView* textView = new BTextView(BRect(0, 0, 300, 200), "markdown-test",
		BRect(0, 0, 300, 200), B_FOLLOW_NONE);
	status = BTranslationUtils::GetStyledText(&styledEditInput, textView,
		&roster);
	Check(status == B_OK, "GetStyledText accepts the STXT output");
	std::string viewText(textView->Text(), textView->TextLength());
	CheckText(viewText, expected, "StyledEdit reads the rendered text");
	delete textView;
}


int
main(int argc, char** argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: translator_test <path-to-MarkdownTranslator>\n");
		return 2;
	}

	BApplication application("application/x-vnd.Haiku-MarkdownTranslator-test");

	BTranslatorRoster roster;
	TestRoster(roster, argv[1]);

	if (sFailures == 0) {
		printf("translator_test: all checks passed\n");
		return 0;
	}

	fprintf(stderr, "translator_test: %d check(s) failed\n", sFailures);
	return 1;
}
