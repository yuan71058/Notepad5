# Makefile for notepad4

PROJ = Notepad5
NAME = $(BINFOLDER)/$(PROJ).exe
OBJDIR = $(BINFOLDER)/obj/$(PROJ)
SRCDIR = ../../src
editlexers_dir = $(SRCDIR)/EditLexers
md4c_dir = ../../md4c
scintilla_dir = ../../scintilla

INCDIR = \
	-I"../../src" \
	-I"../../src/EditLexers" \
	-I"$(md4c_dir)" \
	-I"$(scintilla_dir)/include"

LDFLAGS += -L"$(BINFOLDER)/obj"

# mlang is only used through CoCreateInstance()/vtable calls, and the 32-bit
# mingw-w64 toolchain ships no libmlang.a, so it must not be linked by name
LDLIBS += -limm32

editlexers_src = $(wildcard $(editlexers_dir)/*.cpp)
editlexers_obj = $(patsubst $(editlexers_dir)/%.cpp,$(OBJDIR)/%.obj,$(editlexers_src))

# c_src = $(wildcard $(SRCDIR)/*.c)
# c_obj = $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.obj,$(c_src))

# md4c: the Markdown parser of the preview pane, plain C99
md4c_src = $(wildcard $(md4c_dir)/*.c)
md4c_obj = $(patsubst $(md4c_dir)/%.c,$(OBJDIR)/md4c_%.obj,$(md4c_src))

cpp_src = $(wildcard $(SRCDIR)/*.cpp)
cpp_obj = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.obj,$(cpp_src))

rc_src = $(wildcard $(SRCDIR)/*.rc)
rc_obj = $(patsubst $(SRCDIR)/%.rc,$(OBJDIR)/%.res,$(rc_src))

all: $(NAME)

$(NAME): $(editlexers_obj) $(cpp_obj) $(md4c_obj) $(rc_obj)
	$(CXX) $^ $(LDFLAGS) -lscintilla $(LDLIBS) -o $@

$(md4c_obj): $(OBJDIR)/md4c_%.obj: $(md4c_dir)/%.c
	$(CC) -c $(CPPFLAGS) $(CFLAGS) $(INCDIR) $< -o $(OBJDIR)/$*.obj

$(editlexers_obj): $(OBJDIR)/%.obj: $(editlexers_dir)/%.cpp
	$(CXX) -c $(CPPFLAGS) $(CXXFLAGS) $(INCDIR) $< -o $(OBJDIR)/$*.obj

# $(c_obj): $(OBJDIR)/%.obj: $(SRCDIR)/%.c
# 	$(CC) -c $(CPPFLAGS) $(CFLAGS) $(INCDIR) $< -o $(OBJDIR)/$*.obj

$(cpp_obj): $(OBJDIR)/%.obj: $(SRCDIR)/%.cpp
	$(CXX) -c $(CPPFLAGS) $(CXXFLAGS) $(INCDIR) $< -o $(OBJDIR)/$*.obj

$(rc_obj): $(OBJDIR)/%.res: $(SRCDIR)/%.rc
	$(RC) -c 65001 $(CPPFLAGS) $(RCFLAGS) $< $(OBJDIR)/$*.res

clean:
	@$(RM) -rf $(OBJDIR)
	@$(RM) -f $(NAME)
