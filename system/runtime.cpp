#include <stdint.h>
#include <stddef.h>

namespace UniverseRuntime {

constexpr uint32_t MAX_PROCESSES = 64;
constexpr uint32_t MAX_MESSAGES = 128;
constexpr uint32_t MESSAGE_SIZE = 128;

enum class ProcessState : uint8_t {
    Empty,
    Ready,
    Running,
    Blocked,
    Terminated
};

struct Process {
    uint32_t pid;
    char name[32];
    ProcessState state;
    uint8_t priority;
    uint64_t ticks;
    bool privileged;
};

struct Message {
    uint32_t sender;
    uint32_t receiver;
    uint16_t length;
    char data[MESSAGE_SIZE];
    bool occupied;
};

static Process processes[MAX_PROCESSES];
static Message messages[MAX_MESSAGES];
static uint32_t next_pid = 1;

static void copy_text(char *destination, const char *source,
                      size_t capacity) {
    if (!destination || capacity == 0)
        return;

    size_t i = 0;

    if (source) {
        while (i + 1 < capacity && source[i]) {
            destination[i] = source[i];
            ++i;
        }
    }

    destination[i] = '\0';
}

void initialize() {
    for (uint32_t i = 0; i < MAX_PROCESSES; ++i)
        processes[i] = {};

    for (uint32_t i = 0; i < MAX_MESSAGES; ++i)
        messages[i] = {};

    next_pid = 1;
}

uint32_t create_process(const char *name, uint8_t priority,
                        bool privileged = false) {
    for (uint32_t i = 0; i < MAX_PROCESSES; ++i) {
        if (processes[i].state == ProcessState::Empty ||
            processes[i].state == ProcessState::Terminated) {

            Process &process = processes[i];

            process.pid = next_pid++;
            copy_text(process.name, name, sizeof(process.name));
            process.state = ProcessState::Ready;
            process.priority = priority;
            process.ticks = 0;
            process.privileged = privileged;

            return process.pid;
        }
    }

    return 0;
}

Process *find_process(uint32_t pid) {
    for (uint32_t i = 0; i < MAX_PROCESSES; ++i) {
        if (processes[i].pid == pid &&
            processes[i].state != ProcessState::Empty)
            return &processes[i];
    }

    return nullptr;
}

bool set_process_state(uint32_t pid, ProcessState state) {
    Process *process = find_process(pid);

    if (!process)
        return false;

    process->state = state;
    return true;
}

bool terminate_process(uint32_t pid) {
    Process *process = find_process(pid);

    if (!process)
        return false;

    process->state = ProcessState::Terminated;
    return true;
}

uint32_t process_count() {
    uint32_t count = 0;

    for (const Process &process : processes) {
        if (process.state != ProcessState::Empty &&
            process.state != ProcessState::Terminated)
            ++count;
    }

    return count;
}

bool send_message(uint32_t sender, uint32_t receiver,
                  const char *data, uint16_t length) {
    if (!find_process(sender) || !find_process(receiver) ||
        !data || length == 0 || length > MESSAGE_SIZE)
        return false;

    for (Message &message : messages) {
        if (!message.occupied) {
            message.sender = sender;
            message.receiver = receiver;
            message.length = length;

            for (uint16_t i = 0; i < length; ++i)
                message.data[i] = data[i];

            message.occupied = true;
            return true;
        }
    }

    return false;
}

bool receive_message(uint32_t receiver, Message *output) {
    if (!output)
        return false;

    for (Message &message : messages) {
        if (message.occupied && message.receiver == receiver) {
            *output = message;
            message = {};
            return true;
        }
    }

    return false;
}

}
