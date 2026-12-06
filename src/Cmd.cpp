#include "../include/NLUtils/Cmd.hpp"
#include <cerrno>
#include <filesystem>

#if defined(_WIN32) || defined(_WIN64)
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <windows.h>
#elif defined(__linux__)
    #include <unistd.h>
    #include <sys/wait.h>
    #include <poll.h>
#endif

using namespace NLSystem;

CommandsSession::~CommandsSession() {
    joinWorker();
}

bool CommandsSession::IsBusy() {
    return running.load();
}

int CommandsSession::Wait() {
    joinWorker();
    return lastExitCode;
}

void CommandsSession::joinWorker() {
    if (commandHandler.joinable()) {
        commandHandler.join();
    }
}

struct cbkdata {
    std::string out;
    std::string err;
};

static void ReadCallback(std::string& out, std::string& err, void* custom) {
    auto data = static_cast<cbkdata*>(custom);
    data->out += out;
    data->err += err;
}


#if defined(__linux__)

void CommandsSession::openPipes(int outFd, int errFd, std::function<void(std::string&, std::string&, void*)> callback, void* data) {
    struct pollfd pfd[2] = { {outFd, POLLIN, 0}, {errFd, POLLIN, 0} };
    int active = 2;
    char buf[4096];

    while (active > 0) {
        if (poll(pfd, 2, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        for (int i = 0; i < 2; ++i) {
            if (pfd[i].fd < 0) {
                continue;
            }
            if (!(pfd[i].revents & (POLLIN | POLLHUP | POLLERR))) {
                continue;
            }

            ssize_t r = read(pfd[i].fd, buf, sizeof(buf));

            if (r > 0) {
                if (i == 0) {
                    std::string outStr(buf, static_cast<size_t>(r));
                    std::string errStr;
                    callback(outStr, errStr, data);
                }
                else {
                    std::string outStr;
                    std::string errStr(buf, static_cast<size_t>(r));
                    callback(outStr, errStr, data);
                }
            }
            else if (r < 0 && errno == EINTR) {
                continue;
            }
            else {
                close(pfd[i].fd);
                pfd[i].fd = -1;
                pfd[i].events = 0;
                --active;
            }
        }
    }

    if (pfd[0].fd >= 0) {
        close(pfd[0].fd);
    }
    if (pfd[1].fd >= 0) {
        close(pfd[1].fd);
    }
}

void CommandsSession::waitCommand(pid_t pid) {
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            lastExitCode = -1;
            return;
        }
    }

    if (WIFEXITED(status)) {
        lastExitCode = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status)) {
        lastExitCode = 128 + WTERMSIG(status);
    }
    else {
        lastExitCode = -1;
    }
}

#elif defined(_WIN32) || defined(_WIN64)

void CommandsSession::openPipes(HANDLE outHandle, HANDLE errHandle, std::function<void(std::string&, std::string&, void*)> callback, void* data) {
    std::thread outThread([outHandle, &callback, data]() {
        char buf[4096];
        DWORD bytesRead = 0;
        while (ReadFile(outHandle, buf, sizeof(buf), &bytesRead, NULL) && bytesRead > 0) {
            std::string outChunk(buf, bytesRead);
            std::string errChunk;
            callback(outChunk, errChunk, data);
        }
        CloseHandle(outHandle);
    });

    std::thread errThread([errHandle, &callback, data]() {
        char buf[4096];
        DWORD bytesRead = 0;
        while (ReadFile(errHandle, buf, sizeof(buf), &bytesRead, NULL) && bytesRead > 0) {
            std::string outChunk;
            std::string errChunk(buf, bytesRead);
            callback(outChunk, errChunk, data);
        }
        CloseHandle(errHandle);
    });

    outThread.join();
    errThread.join();
}

void CommandsSession::waitCommand(HANDLE processHandle) {
    WaitForSingleObject(processHandle, INFINITE);

    DWORD exitCode = 0;
    if (GetExitCodeProcess(processHandle, &exitCode)) {
        lastExitCode = static_cast<int>(exitCode);
    }
    else {
        lastExitCode = -1;
    }

    CloseHandle(processHandle);
}

#endif

int CommandsSession::Run(const std::vector<std::string>& cmdLine, std::string& out, std::string& err, std::string cwd) {
    joinWorker();

    out.clear();
    err.clear();
    cbkdata data;

    if (cmdLine.empty()) {
        errno = EINVAL;
        return -1;
    }

#if defined(__linux__)
    std::vector<char*> cArgs;
    cArgs.reserve(cmdLine.size() + 1);
    for (auto& p : cmdLine) {
        cArgs.push_back(const_cast<char*>(p.c_str()));
    }
    cArgs.push_back(nullptr);

    int op[2];
    int ep[2];

    if (pipe(op) < 0) {
        return -1;
    }

    if (pipe(ep) < 0) {
        int e = errno;
        close(op[0]);
        close(op[1]);
        errno = e;
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        int e = errno;
        close(op[0]);
        close(op[1]);
        close(ep[0]);
        close(ep[1]);
        errno = e;
        return -1;
    }

    if (pid == 0) {
        if (dup2(op[1], STDOUT_FILENO) < 0) {
            _exit(126);
        }
        if (dup2(ep[1], STDERR_FILENO) < 0) {
            _exit(126);
        }
        if (op[0] > STDERR_FILENO) {
            close(op[0]);
        }
        if (ep[0] > STDERR_FILENO) {
            close(ep[0]);
        }
        if (op[1] > STDERR_FILENO) {
            close(op[1]);
        }
        if (ep[1] > STDERR_FILENO) {
            close(ep[1]);
        }
        if (!cwd.empty()) {
            std::filesystem::path cwdPath(cwd);
            if (chdir(cwdPath.c_str()) < 0) {
                _exit(126);
            }
        }
        execvp(cArgs[0], cArgs.data());
        _exit(127);
    }

    close(op[1]);
    close(ep[1]);

    openPipes(op[0], ep[0], ReadCallback, &data);
    waitCommand(pid);
    out = data.out;
    err = data.err;
    return lastExitCode;

#elif defined(_WIN32) || defined(_WIN64)
    std::string winCmdLine;
    for (size_t i = 0; i < cmdLine.size(); ++i) {
        if (i > 0) {
            winCmdLine += ' ';
        }

        const std::string& arg = cmdLine[i];

        bool needQuote = arg.empty();
        if (!needQuote) {
            for (char c : arg) {
                if (c == ' ' || c == '\t' || c == '"') {
                    needQuote = true;
                    break;
                }
            }
        }

        if (!needQuote) {
            winCmdLine += arg;
            continue;
        }

        winCmdLine += '"';
        size_t backslashes = 0;
        for (char c : arg) {
            if (c == '\\') {
                ++backslashes;
                continue;
            }
            if (c == '"') {
                winCmdLine.append(backslashes * 2 + 1, '\\');
                winCmdLine += '"';
                backslashes = 0;
                continue;
            }
            winCmdLine.append(backslashes, '\\');
            winCmdLine += c;
            backslashes = 0;
        }
        winCmdLine.append(backslashes * 2, '\\');
        winCmdLine += '"';
    }

    SECURITY_ATTRIBUTES sa = {};
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;

    HANDLE hOutRead = NULL;
    HANDLE hOutWrite = NULL;
    HANDLE hErrRead = NULL;
    HANDLE hErrWrite = NULL;

    if (!CreatePipe(&hOutRead, &hOutWrite, &sa, 0)) {
        return -1;
    }

    if (!CreatePipe(&hErrRead, &hErrWrite, &sa, 0)) {
        CloseHandle(hOutRead);
        CloseHandle(hOutWrite);
        return -1;
    }

    if (!SetHandleInformation(hOutRead, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(hErrRead, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(hOutRead);
        CloseHandle(hOutWrite);
        CloseHandle(hErrRead);
        CloseHandle(hErrWrite);
        return -1;
    }

    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hOutWrite;
    si.hStdError = hErrWrite;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi = {};

    std::vector<char> cmdBuf(winCmdLine.begin(), winCmdLine.end());
    cmdBuf.push_back('\0');

    std::string cwdStr;
    if (!cwd.empty()) {
        cwdStr = std::filesystem::path(cwd).string();
    }

    BOOL created = CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, TRUE, 0, NULL,
        cwdStr.empty() ? NULL : cwdStr.c_str(), &si, &pi);

    CloseHandle(hOutWrite);
    CloseHandle(hErrWrite);

    if (!created) {
        CloseHandle(hOutRead);
        CloseHandle(hErrRead);
        return -1;
    }

    CloseHandle(pi.hThread);

    openPipes(hOutRead, hErrRead, ReadCallback, &data);
    waitCommand(pi.hProcess);
    out = data.out;
    err = data.err;
    return lastExitCode;
#endif
}

int CommandsSession::RunWithShell(const std::string& cmdLine, std::string& out, std::string& err, std::string cwd) {
#if defined(__linux__)
    return Run({"sh", "-c", cmdLine}, out, err, cwd);
#elif defined(_WIN32) || defined(_WIN64)
    return Run({"cmd.exe", "/c", cmdLine}, out, err, cwd);
#endif
}

int CommandsSession::RunNoWait(const std::vector<std::string>& cmdLine, std::function<void(std::string&, std::string&, void*)> callback, void* custom, std::string cwd) {
    joinWorker();

    if (cmdLine.empty()) {
        errno = EINVAL;
        return -1;
    }

#if defined(__linux__)
    std::vector<char*> cArgs;
    cArgs.reserve(cmdLine.size() + 1);
    for (auto& p : cmdLine) {
        cArgs.push_back(const_cast<char*>(p.c_str()));
    }
    cArgs.push_back(nullptr);

    int op[2];
    int ep[2];

    if (pipe(op) < 0) {
        return -1;
    }

    if (pipe(ep) < 0) {
        int e = errno;
        close(op[0]);
        close(op[1]);
        errno = e;
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        int e = errno;
        close(op[0]);
        close(op[1]);
        close(ep[0]);
        close(ep[1]);
        errno = e;
        return -1;
    }

    if (pid == 0) {
        if (dup2(op[1], STDOUT_FILENO) < 0) {
            _exit(126);
        }
        if (dup2(ep[1], STDERR_FILENO) < 0) {
            _exit(126);
        }
        if (op[0] > STDERR_FILENO) {
            close(op[0]);
        }
        if (ep[0] > STDERR_FILENO) {
            close(ep[0]);
        }
        if (op[1] > STDERR_FILENO) {
            close(op[1]);
        }
        if (ep[1] > STDERR_FILENO) {
            close(ep[1]);
        }
        if (!cwd.empty()) {
            std::filesystem::path cwdPath(cwd);
            if (chdir(cwdPath.c_str()) < 0) {
                _exit(126);
            }
        }
        execvp(cArgs[0], cArgs.data());
        _exit(127);
    }

    close(op[1]);
    close(ep[1]);

    running = true;
    commandHandler = std::thread([this, pid, readOut = op[0], readErr = ep[0], callback, custom]() {
        openPipes(readOut, readErr, callback, custom);
        waitCommand(pid);
        running = false;
    });

    return static_cast<int>(pid);

#elif defined(_WIN32) || defined(_WIN64)
    std::string winCmdLine;
    for (size_t i = 0; i < cmdLine.size(); ++i) {
        if (i > 0) {
            winCmdLine += ' ';
        }

        const std::string& arg = cmdLine[i];

        bool needQuote = arg.empty();
        if (!needQuote) {
            for (char c : arg) {
                if (c == ' ' || c == '\t' || c == '"') {
                    needQuote = true;
                    break;
                }
            }
        }

        if (!needQuote) {
            winCmdLine += arg;
            continue;
        }

        winCmdLine += '"';
        size_t backslashes = 0;
        for (char c : arg) {
            if (c == '\\') {
                ++backslashes;
                continue;
            }
            if (c == '"') {
                winCmdLine.append(backslashes * 2 + 1, '\\');
                winCmdLine += '"';
                backslashes = 0;
                continue;
            }
            winCmdLine.append(backslashes, '\\');
            winCmdLine += c;
            backslashes = 0;
        }
        winCmdLine.append(backslashes * 2, '\\');
        winCmdLine += '"';
    }

    SECURITY_ATTRIBUTES sa = {};
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;

    HANDLE hOutRead = NULL;
    HANDLE hOutWrite = NULL;
    HANDLE hErrRead = NULL;
    HANDLE hErrWrite = NULL;

    if (!CreatePipe(&hOutRead, &hOutWrite, &sa, 0)) {
        return -1;
    }

    if (!CreatePipe(&hErrRead, &hErrWrite, &sa, 0)) {
        CloseHandle(hOutRead);
        CloseHandle(hOutWrite);
        return -1;
    }

    if (!SetHandleInformation(hOutRead, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(hErrRead, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(hOutRead);
        CloseHandle(hOutWrite);
        CloseHandle(hErrRead);
        CloseHandle(hErrWrite);
        return -1;
    }

    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = hOutWrite;
    si.hStdError = hErrWrite;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi = {};

    std::vector<char> cmdBuf(winCmdLine.begin(), winCmdLine.end());
    cmdBuf.push_back('\0');

    std::string cwdStr;
    if (!cwd.empty()) {
        cwdStr = std::filesystem::path(cwd).string();
    }

    BOOL created = CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, TRUE, 0, NULL,
        cwdStr.empty() ? NULL : cwdStr.c_str(), &si, &pi);

    CloseHandle(hOutWrite);
    CloseHandle(hErrWrite);

    if (!created) {
        CloseHandle(hOutRead);
        CloseHandle(hErrRead);
        return -1;
    }

    CloseHandle(pi.hThread);

    running = true;
    commandHandler = std::thread([this, processHandle = pi.hProcess, hOutRead, hErrRead, callback, custom]() {
        openPipes(hOutRead, hErrRead, callback, custom);
        waitCommand(processHandle);
        running = false;
    });

    return static_cast<int>(pi.dwProcessId);
#endif
}

int CommandsSession::RunWithShellNoWait(const std::string& cmdLine, std::function<void(std::string&, std::string&, void*)> callback, void* custom, std::string cwd) {
#if defined(__linux__)
    return RunNoWait({"sh", "-c", cmdLine}, callback, custom, cwd);
#elif defined(_WIN32) || defined(_WIN64)
    return RunNoWait({"cmd.exe", "/c", cmdLine}, callback, custom, cwd);
#endif
}