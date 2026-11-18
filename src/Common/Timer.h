#ifndef TIMER_H
#define TIMER_H

// Custom includes
#include <chrono>
#include <string>

class RunTimer {
  public:
    void        startTimer();
    int         endTimer();
    std::string endTimerFormatted();

    static std::string formatDuration(long long totalSeconds);

  private:
    // Aliases
    using Clock      = std::chrono::steady_clock;
    using TimePoint  = std::chrono::time_point<Clock>;

    TimePoint startTime;
    TimePoint endTime;
};

#endif // End of header


#ifdef  TIMER_IMPL
#ifndef TIMER_IMPL_H
#define TIMER_IMPL_H
// Implementation

void RunTimer::startTimer(){
  startTime = Clock::now();
}

int RunTimer::endTimer() {
  endTime = Clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
  return static_cast<int>(elapsed.count());
}

std::string RunTimer::endTimerFormatted() {
  return formatDuration(endTimer());
}

std::string RunTimer::formatDuration(long long totalSeconds) {
  if (totalSeconds < 0) totalSeconds = 0;

  const long long h = totalSeconds / 3600;
  const long long m = (totalSeconds % 3600) / 60;
  const long long s = totalSeconds % 60;

  std::string out;
  if (h > 0)           out += std::to_string(h) + "h";
  if (h > 0 || m > 0)  out += std::to_string(m) + "min";
  out += std::to_string(s) + "s";
  return out;
}

#endif
#endif
