#ifndef POP_H_H
#define POP_H_H

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <stdbool.h>

#define popLog(level, ...)\
popLogImpl(level, __FILE__, __LINE__, __VA_ARGS__)

#define cmdAppend(cmd, ...)\
cmdAppendImpl(cmd, sizeof((const char *[]){__VA_ARGS__}) / sizeof((const char *[]){__VA_ARGS__}[0]), __VA_ARGS__)

typedef enum LogLevel {
    POP_INFO = 0,
    POP_ERROR = 1
} LogLevel;

typedef struct Cmd {
    char **argv;
    size_t count;
    size_t capacity;
} Cmd;

bool pop(Cmd *cmd);
void popLogImpl(LogLevel level, const char *file, int line, const char *format, ...);
bool cmdAppendImpl(Cmd *cmd, size_t count, ...);

#if defined(POP_IMPLEMENTATION)
bool pop(Cmd *cmd)
{
    pid_t mainPid = fork();
    if (mainPid == -1) {
	popLog(POP_ERROR, "Failed to create child process: %s\n", strerror(errno));
	return false;
    }
    if (mainPid == 0) {
	if (execvp(cmd->argv[0], (char *const *)cmd->argv) == -1) {
	    popLog(POP_ERROR, "Failed to execute %s: %s", cmd->argv[0], strerror(errno));
	    _exit(1);
	}
    }
    int status;
    if (waitpid(mainPid, &status, 0) == -1) {
	popLog(POP_ERROR, "Failed to wait for child process: %s", strerror(errno));
	return false;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
	popLog(POP_ERROR, "Compilation failed\n");
	return false;
    }
    return true;
}

void popLogImpl(LogLevel level, const char *file, int line, const char *format, ...)
{
    if (level != POP_ERROR && level != POP_INFO) {
	popLog(POP_ERROR, "Invaild log level\n");
	return;
    }
    
    const char *const LevelName[] = {
	[POP_INFO] = "POP_INFO", 
	[POP_ERROR] = "POP_ERROR"
    };
    FILE *stream = NULL;
    
    if (level == POP_ERROR) {
	stream = stderr;
	fprintf(stream, "\x1b[31m[%s] %s:%d: \x1b[0m", LevelName[level], file, line);
	fflush(stream);
    }
    else {
	stream = stdout;
	fprintf(stdout, "\x1b[32m[%s] \x1b[0m", LevelName[level]);
	fflush(stream);
    }
    
    va_list args;
    va_start(args, format); 
    vfprintf(stream, format, args);
    fflush(stream);
    va_end(args);
}

bool cmdAppendImpl(Cmd *cmd, size_t count, ...)
{
    va_list args;
    va_start(args, count);
    for (; count > 0; --count) {
	const char *arg = va_arg(args, const char *);
	size_t argLen = sizeof(*arg) * strlen(arg);
	
	while (cmd->count + 1 >= cmd->capacity) {
	    size_t newCapacity = (cmd->capacity) ? cmd->capacity * 2 : 256;
	    char **newArgv = realloc(cmd->argv, sizeof(*cmd->argv) * newCapacity);
	    if (!newArgv) {
		va_end(args);
		popLog(POP_ERROR, "Failed to reallocate memory\n");
		return false;
	    }
	    cmd->argv = newArgv;
	    cmd->capacity = newCapacity;
	}
	char *argCopy = malloc(argLen + 1);
	if (!argCopy) {
	    popLog(POP_ERROR, "Failed to allocate memory\n");
	    va_end(args);
	    return false;
	}
	memcpy(argCopy, arg, argLen + 1);
	cmd->argv[cmd->count++] = argCopy;
	cmd->argv[cmd->count] = NULL;
    }
    va_end(args);
    return true;
}

#endif

#endif
