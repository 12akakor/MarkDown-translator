# MarkdownTranslator - Markdown document translator add-on for Haiku/RenkuOS.
#
#   make          -> ./MarkdownTranslator (translator add-on) and test binary
#   make test     -> portable core tests (any OS) and add-on tests on Haiku
#   make install  -> copies the add-on to your user translators folder
#   sh packaging/build-hpkg.sh -> builds the .hpkg (on Haiku R1/beta6)

.DEFAULT_GOAL := all

NAME     := MarkdownTranslator
RDEF     := src/MarkdownTranslator.rdef
CC       ?= gcc
CXX      ?= g++
CFLAGS   ?= -O2 -g
CXXFLAGS ?= -O2 -g
LDFLAGS  ?=
override CXXFLAGS += -std=c++17 -Wall -Wno-multichar
override CFLAGS   += -std=c99 -Wall
UNAME    := $(shell uname -s)

MD4C_DIR := third_party/md4c
INCLUDES := src $(MD4C_DIR)
CORE_SRCS := src/MarkdownCore.cpp
ADDON_SRCS := src/MarkdownTranslator.cpp
MD4C_SRCS := $(MD4C_DIR)/md4c.c $(MD4C_DIR)/md4c-html.c $(MD4C_DIR)/entity.c

CORE_OBJS := $(patsubst src/%.cpp,obj/core/%.o,$(CORE_SRCS))
MD4C_OBJS := $(patsubst $(MD4C_DIR)/%.c,obj/core/md4c/%.o,$(MD4C_SRCS))
ADDON_OBJS := $(patsubst src/%.cpp,obj/addon/%.o,$(ADDON_SRCS))
TEST_BIN := obj/core/core_test
DOCUMENT_TEST_BIN := obj/core/document_test
TRANSLATOR_TEST_BIN := obj/tests/translator_test

obj/core/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -fPIC $(addprefix -I,$(INCLUDES)) -MMD -MP -c $< -o $@

obj/core/md4c/%.o: $(MD4C_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -fPIC -I$(MD4C_DIR) -MMD -MP -c $< -o $@

obj/core/core_test.o: tests/core_test.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(addprefix -I,$(INCLUDES)) -MMD -MP -c $< -o $@

$(TEST_BIN): $(CORE_OBJS) $(MD4C_OBJS) obj/core/core_test.o
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@

obj/core/document_test.o: tests/document_test.cpp tests/document_cases.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(addprefix -I,$(INCLUDES)) -MMD -MP -c $< -o $@

$(DOCUMENT_TEST_BIN): $(CORE_OBJS) $(MD4C_OBJS) obj/core/document_test.o
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@

ifeq ($(UNAME),Haiku)
LIBS := -lbe -ltranslation -llocalestub
INSTALL_DIR := $(shell finddir B_USER_NONPACKAGED_DIRECTORY)/add-ons/translators

all: check-platform $(NAME) $(TRANSLATOR_TEST_BIN)

obj/addon/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -fPIC $(addprefix -I,$(INCLUDES)) -MMD -MP -c $< -o $@

$(NAME): $(ADDON_OBJS) $(CORE_OBJS) $(MD4C_OBJS) $(RDEF)
	@mkdir -p obj
	$(CXX) $(LDFLAGS) -shared -o $@ $(ADDON_OBJS) $(CORE_OBJS) $(MD4C_OBJS) $(LIBS)
	rc -o obj/$(NAME).rsrc $(RDEF)
	xres -o $@ obj/$(NAME).rsrc

obj/tests/translator_test.o: tests/translator_test.cpp tests/document_cases.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(addprefix -I,$(INCLUDES)) -MMD -MP -c $< -o $@

$(TRANSLATOR_TEST_BIN): obj/tests/translator_test.o
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LIBS)

test: $(TEST_BIN) $(DOCUMENT_TEST_BIN) $(TRANSLATOR_TEST_BIN)
	./$(TEST_BIN)
	./$(DOCUMENT_TEST_BIN)
	./$(TRANSLATOR_TEST_BIN) ./$(NAME)

install: all
	mkdir -p "$(INSTALL_DIR)"
	cp $(NAME) "$(INSTALL_DIR)/$(NAME)"
else
all: check-platform

test: $(TEST_BIN) $(DOCUMENT_TEST_BIN)
	./$(TEST_BIN)
	./$(DOCUMENT_TEST_BIN)
endif

check-platform:
ifeq ($(UNAME),Haiku)
	@true
else
	@echo "$(NAME) needs Haiku or RenkuOS to build the add-on."
	@echo "Run 'make test' to build and run the portable core tests."
	@false
endif

-include $(CORE_OBJS:.o=.d) $(MD4C_OBJS:.o=.d) $(ADDON_OBJS:.o=.d)
-include obj/core/core_test.d obj/core/document_test.d obj/tests/translator_test.d

clean:
	rm -rf obj $(NAME)

.PHONY: all check-platform test install clean
