#include <array>
#include <cstdint>
#include <stdexcept>
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

struct Counters {
    std::array<int, 4> fd{};
    static void require(bool ok) {
        if (!ok) throw std::runtime_error("user-space perf group unavailable or multiplexed");
    }

    Counters() {
        perf_event_attr attr{};
        attr.size = sizeof attr;
        attr.type = PERF_TYPE_HARDWARE;
        attr.exclude_kernel = attr.exclude_hv = 1;
        attr.read_format =
            PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        int lead = -1;
        std::size_t i = 0;
        for (auto event : {PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS,
                           PERF_COUNT_HW_BRANCH_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES}) {
            attr.config = event;
            attr.pinned = attr.disabled = lead < 0;
            fd[i] = static_cast<int>(syscall(SYS_perf_event_open, &attr, 0, -1, lead, 0));
            require(fd[i++] >= 0);
            lead = fd[0];
        }
    }
    ~Counters() {
        for (auto f : fd) close(f);
    }
    void start() const {
        require(ioctl(fd[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP) == 0);
        require(ioctl(fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) == 0);
    }
    auto stop() const {
        require(ioctl(fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP) == 0);
        std::array<std::uint64_t, 7> counts{};
        require(read(fd[0], counts.data(), sizeof counts) == sizeof counts);
        require(counts[0] == fd.size() && counts[1] && counts[1] == counts[2]);
        return counts;
    }
};
