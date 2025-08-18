#ifdef _WIN32
# define EXE_SUFFIX ".exe"
#else
# define EXE_SUFFIX ""
#endif

#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif

#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "nob.h"

static bool go_run_nob_inside(Nob_Cmd* cmd, const char* dir) {
    size_t temp = nob_temp_save();
    const char* cur = nob_get_current_dir_temp();
    assert(cur);
    cur = nob_temp_realpath(cur);
    if(!nob_set_current_dir(dir)) return false;
    if(nob_file_exists("nob"EXE_SUFFIX) != 1) {
        nob_cmd_append(cmd, NOB_REBUILD_URSELF("nob"EXE_SUFFIX, "nob.c"));
        if(!nob_cmd_run_sync_and_reset(cmd)) return false;
    }
    nob_cmd_append(cmd, "./nob"EXE_SUFFIX);
    bool res = nob_cmd_run_sync_and_reset(cmd);
    assert(nob_set_current_dir(cur));
    nob_temp_rewind(temp);
    return res;
}

static bool walk_directory(
    File_Paths* dirs,
    File_Paths* c_sources,
    const char* path
) {
    DIR *dir = opendir(path);
    if(!dir) {
        nob_log(NOB_ERROR, "Could not open directory %s: %s", path, strerror(errno));
        return false;
    }
    errno = 0;
    struct dirent *ent;
    while((ent = readdir(dir))) {
        if(strcmp(ent->d_name, "..") == 0 || strcmp(ent->d_name, ".") == 0) continue;
        const char* fext = nob_get_ext(ent->d_name);
        size_t temp = nob_temp_save();
        const char* p = nob_temp_sprintf("%s/%s", path, ent->d_name); 
        Nob_File_Type type = nob_get_file_type(p);
        if(type == NOB_FILE_DIRECTORY) {
            da_append(dirs, p);
            if(!walk_directory(dirs, c_sources, p)) {
                closedir(dir);
                return false;
            }
            continue;
        }
        if(strcmp(fext, "c") == 0) {
            nob_da_append(c_sources, p);
            continue;
        }
        nob_temp_rewind(temp);
    }
    closedir(dir);
    return true;
}

bool disassemble_example(Cmd* cmd, const char* filename){
    cmd->count = 0;
    cmd_append(cmd,"riscv64-unknown-elf-objdump", "-b", "binary", "-m", "riscv:rv32", "-M", "numeric", "-M", "no-aliases","-D", filename);
    return cmd_run_sync_and_reset(cmd);
}

int main(int argc, char** argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);
    Cmd cmd = { 0 };
    char* cc = getenv("CC");

    char* program_name = shift_args(&argc,&argv);

    enum {
        EXAMPLE_NONE,
        EXAMPLE_COUNTER
    } chosen_disassemble_example = EXAMPLE_NONE;
    bool run = false;
    bool gdb = false;
    File_Paths args_to_pass = {0};


    bool collecting_args = false;
    while(argc){
        char* arg = shift_args(&argc,&argv);

        if(collecting_args){
            da_append(&args_to_pass, arg);
            continue;
        }

        if(strcmp(arg, "run") == 0){
            run = true;
            continue;
        }
        else if(strcmp(arg, "-gdb") == 0) gdb = true;
        
        else if(strcmp(arg, "disasm") == 0){
            if(argc == 0) {
                nob_log(NOB_ERROR, "expected example name after disasm");
                return 1;
            }
            char* example_name = shift_args(&argc, &argv);
            if(strcmp(example_name, "counter") == 0){
                chosen_disassemble_example = EXAMPLE_COUNTER;
                continue;
            }
            
            nob_log(NOB_ERROR, "unknown example %s\n(we only support examples [counter])", example_name);
            return 1;
        }

        else if(strcmp(arg, "--") == 0){
            collecting_args = true;
            continue;
        }
        else{
            nob_log(NOB_ERROR, "Unknown argument: %s", arg);
            return 1;
        }

    }

    // TODO: automatic checks for the compiler 
    // available on the system. Maybe default to clang on bimbows
    #ifndef _WIN32
    if(!cc) cc = "cc";
    #else
    if(!cc) cc = "clang";
    #endif
    setenv("CC", cc, 0);
    char* bindir = getenv("BINDIR");
    if(!bindir) bindir = "build";
    if(!mkdir_if_not_exists(bindir)) return 1;
    setenv("BINDIR", nob_temp_realpath(bindir), 0);

    //examples
    if(!go_run_nob_inside(&cmd, "examples/counter")) return 1;

    if(chosen_disassemble_example != EXAMPLE_NONE){
        switch(chosen_disassemble_example){
            case EXAMPLE_COUNTER: {
                return disassemble_example(&cmd, "build/counter/counter.bin");
            } break;
            case EXAMPLE_NONE: UNREACHABLE("args fucked up");
        }
    }

    nob_minimal_log_level = NOB_WARNING;
    if(!mkdir_if_not_exists(bindir)) return 1;
    if(!mkdir_if_not_exists(temp_sprintf("%s/frisc", bindir))) return 1;
    nob_minimal_log_level = NOB_INFO;
    
    File_Paths dirs = { 0 }, c_sources = { 0 };
    const char* src_dir = "src";
    size_t src_prefix_len = strlen(src_dir)+1;
    if(!walk_directory(&dirs, &c_sources, src_dir)) return 1;
    for(size_t i = 0; i < dirs.count; ++i) {
        nob_minimal_log_level = NOB_WARNING;
        if(!mkdir_if_not_exists(temp_sprintf("%s/frisc/%s", bindir, dirs.items[i] + src_prefix_len))) return 1;
        nob_minimal_log_level = NOB_INFO;
    }
    File_Paths objs = { 0 };
    String_Builder stb = { 0 };
    File_Paths pathb = { 0 };
    for(size_t i = 0; i < c_sources.count; ++i) {
        const char* src = c_sources.items[i];
        const char* out = temp_sprintf("%s/frisc/%.*s.o", bindir, (int)(strlen(src + src_prefix_len)-2), src + src_prefix_len);
        da_append(&objs, out);
        if(!nob_c_needs_rebuild1(&stb, &pathb, out, src)) continue;
        // C compiler
        cmd_append(&cmd, cc);
        // Warnings
        cmd_append(&cmd,
            "-Wall",
            "-Wextra",
            "-Wno-unused-function",
    // on binbows there are SOOOO many warnings and some of them are unfixable so frick it
    #ifndef _WIN32
        #if 0
            "-pedantic",
            "-Werror",
        #endif
    #else
        "-D_CRT_SECURE_NO_WARNINGS", "-Wno-deprecated-declarations",
    #endif
        );
        // Actual compilation
        cmd_append(&cmd,
            "-MP", "-MMD", "-O0", "-g", "-c",
            src,
            "-o", out,
        );
        if(!cmd_run_sync_and_reset(&cmd)) return 1;
    }

    const char* exe = temp_sprintf("%s/frisc/frisc" EXE_SUFFIX, bindir);

    if(needs_rebuild(exe, objs.items, objs.count)) {
        cmd_append(&cmd, cc, "-o", exe);
        da_append_many(&cmd, objs.items, objs.count);
    #ifdef _WIN32
        cmd_append(&cmd, "-lws2_32", "-g");
    #endif
        if(!cmd_run_sync_and_reset(&cmd)) return 1;
    }

    if(run){
        if(gdb) {
            cmd_append(&cmd, "gdb", temp_sprintf("./%s", exe), "--args");
        }
        cmd_append(&cmd, temp_sprintf("./%s", exe));
        da_append_many(&cmd, args_to_pass.items, args_to_pass.count);
        if(!cmd_run_sync_and_reset(&cmd)) return 1;
    }
}

