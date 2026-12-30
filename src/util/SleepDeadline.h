#pragma once

#include <Arduino.h>

// One time limit for the downloads on the way into sleep (photos, dictionary,
// fonts), so together they can't keep Wi-Fi on for minutes. Each job also
// keeps its own limit.
class SleepDeadline {
 public:
  explicit SleepDeadline(const unsigned long budgetMs) : started_(millis()), budgetMs_(budgetMs) {}
  bool passed() const { return millis() - started_ > budgetMs_; }
  unsigned long remainingMs() const {
    const unsigned long used = millis() - started_;
    return used >= budgetMs_ ? 0 : budgetMs_ - used;
  }

 private:
  unsigned long started_;
  unsigned long budgetMs_;
};
