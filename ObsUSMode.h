#ifndef OBSUSMODE_H
#define OBSUSMODE_H

class ObsUSMode {
public:
    void init();   // Initialize mode state
    void reset();  // Reset turn/pause state on mode entry
    void update(); // Run obstacle avoidance logic

    void setPaused(bool paused);
    bool isPaused() const;

    long leftCm() const;
    long centerCm() const;
    long rightCm() const;
    const char* direction() const;
};

#endif
