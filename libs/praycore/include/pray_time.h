
#ifndef PRAY_TIME_H
#define PRAY_TIME_H

/*
 * Time in the game, which can pass slower than on the clock.
 *
 * fixedUpdate always covers prayTimeFixedDelta, whatever the frame rate is. That
 * keeps physics stable and makes it behave the same on every computer. The steps
 * rarely end exactly when a frame is drawn, so for smooth movement, draw things
 * between their last two positions:
 *
 * Vector3 drawn = Vector3Lerp(previousPosition, position, prayTimeStepProgress());
 *
 * Every scene starts at normal speed. praySceneSetFixedRate changes the rate.
 */

// How long this frame is, at the speed of the game. For lateUpdate and drawing:
// in gameUpdate it is still that of the frame before.
float prayTimeDelta(void);
float prayTimeFixedDelta(void);

// How far the game is between the last step, 0, and the next one, 1
float prayTimeStepProgress(void);

// 1 is normal, less is slow motion, and 0 pauses. Setting it in gameUpdate changes the same frame.
void prayTimeSetScale(float scale);
float prayTimeGetScale(void);

// For the engine, and for tests without a window
void prayTimeStart(int stepsPerSecond);
int prayTimeAdvance(float frameSeconds); // Returns how many steps to run

#endif // PRAY_TIME_H
