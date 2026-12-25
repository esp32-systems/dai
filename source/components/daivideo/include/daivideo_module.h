// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      daivideo_module.h
//      Purpose :   The DAI's video : a list of lines from the top of RAM down.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

void DAIVideoInitialise(const uint8_t *ram,const uint8_t *charRom);
void DAIVideoStartFrame(bool draw);                                                 // false : nothing is drawn
bool DAIVideoBlanking(int line);                                                    // The page blanking signal (IN7)
void DAIVideoLine(int line);                                                        // The beam has passed this line
void DAIVideoEndFrame(void);
void DAIVideoRedraw(void);                                                          // All of it again, next frame
void DAIVideoSetCharRom(const uint8_t *charRom);                                    // Another font : all drawn again
