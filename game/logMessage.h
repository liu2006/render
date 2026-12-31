#ifndef L_LOG_MESSAGE_H_
#define L_LOG_MESSAGE_H_

#define logMessage(level, ...)\
logMessageImpl(level, __FILE__, __LINE__, __VA_ARGS__)

void logMessageImpl(LogLevel level, const char *file, int line, const char *format, ...);

#if defined(LOG_MESSAGE_IMPLEMENTATION)
    void logMessageImpl(LogLevel level, const char *file, int line, const char *format, ...)
     {
	if (level != POP_ERROR && level != POP_INFO) {
	    logMessage(POP_ERROR, "Invaild log level\n");
	    return;
	}
	
	const char *const levelName[] = {
	    [POP_INFO] = "INFO", 
	    [POP_ERROR] = "POP_ERROR"
	};
    
	FILE *stream = nullptr;
    
	if (level == POP_ERROR) {
	    stream = stderr;
	    fprintf(stream, "\x1b[31m[%s] %s:%d: \x1b[0m", levelName[level], file, line);
	    fflush(stream);
	} else {
	    stream = stdout;
	    fprintf(stdout, "\x1b[32m[%s] \x1b[0m", levelName[level]);
	    fflush(stream);
	}
    
	va_list args;
	va_start(args, format); 
	vfprintf(stream, format, args);
	fflush(stream);
	va_end(args);
    }
#endif
#endif
