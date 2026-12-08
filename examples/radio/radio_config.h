#ifndef COURSE_RADIO_CONFIG_H
#define COURSE_RADIO_CONFIG_H

/* Edit these two values, then rebuild and flash each board.
 * Board 1: local 1, recipient 2. Board 2: local 2, recipient 1.
 * Both boards must use the same COURSE_GROUP frequency setting.
 */
#define COURSE_NODE_ADDRESS 1
#define COURSE_RECIPIENT    2

#if COURSE_NODE_ADDRESS < 1 || COURSE_NODE_ADDRESS > 254
#error "Local node address must be 1 through 254"
#endif
#if COURSE_RECIPIENT < 1 || COURSE_RECIPIENT > 255
#error "Recipient must be 1 through 254, or 255 for broadcast"
#endif
#if COURSE_NODE_ADDRESS == COURSE_RECIPIENT
#error "Local and recipient addresses must differ"
#endif

#endif
