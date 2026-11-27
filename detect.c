// hobot.c -- Poor Go-playing engine

#include "hobot.h"
static int   delta[] = { -N - 1,   1,  N + 1,   -1, -N,  W,  N, -W };


int line_height(Point pt, int size)
{
    div_t d = div(pt, N + 1);

    // Convert internal row to board-local row.
    int row = d.quot - (N - size);
    int col = d.rem;

    if (row > size / 2)
        row = size + 1 - row;

    if (col > size / 2)
        col = size + 1 - col;

    return (row < col ? row : col) - 1;
}

int empty_area(Position* pos, Point pt, int dist)
// Check whether there are any stones in Manhattan distance up to dist
{
    int   k;
    Point n;
    FORALL_NEIGHBORS(pos, pt, k, n) 
    {
        if (point_is_color(pos, n))
            return 0;
        else if (point_color(pos, n) == EMPTY
             && dist > 1 
             && !empty_area(pos, n, dist - 1))
            return 0;
    }
    return 1;
}

int no_stones_of_color(Position* pos, Point pt, int dist, Color color)
// Check whether there are any stones in Manhattan distance up to dist
{
    int   k;
    Point n;
    FORALL_NEIGHBORS(pos, pt, k, n) {

        if (point_is_color(pos, n))
            return 0;

        else if (point_color(pos, n) == EMPTY
             || point_color(pos, n) == color) 
        {
                if (dist > 1
                && !no_stones_of_color(pos, n, dist - 1, color))
                    return 0;
        }
    }

    return 1;
}

int get_min_libs_for(Position* pos, Point pt, Color c)
{
    if (point_color(pos, pt) != EMPTY)
        return 10;

    int k;
    Point new_point;
    int min_libs = 10;
    FORALL_NEIGHBORS(pos, pt, k, new_point) {
        if (point_color(pos, new_point) == c) {

            Block b = point_block(pos, new_point);

            int libs = block_nlibs(pos, b);
            if (libs < min_libs)
                min_libs = libs;
        }
    }

    return min_libs;
}


int get_min_libs(Position* pos, Point pt) {

    if (point_color(pos, pt) != EMPTY)
    {
        return MAX_LIB_CNT;
    }

    int k;
    Point new_pt;
    int min_libs = MAX_LIB_CNT;
    FORALL_NEIGHBORS(pos, pt, k, new_pt) {
        if (point_color(pos, new_pt) != EMPTY) 
        {    
            if (point_color(pos, new_pt) == OUT)
                continue; // fixes edge

            Block b = point_block(pos, new_pt);

            int libs = block_nlibs(pos, b);
            if (libs < min_libs)
                min_libs = libs;
        }
    }

    return min_libs;
}

int has_two_lib_neighbour(
    Position* pos, Point pt, Color color)
{
    if (point_color(pos, pt) != EMPTY)
        return 0;

    int k;
    Point n;

    FORALL_NEIGHBORS(pos, pt, k, n) {
        if (point_color(pos, n) != color)
            continue;

        if (block_nlibs(pos, point_block(pos, n)) == 3)
            return 1;
    }

    return 0;
}

int is_two_lib_defense(Position* pos, Point pt)
{
    if (point_color(pos, pt) != EMPTY)
        return 0;

    Color us = board_color_to_play(pos);

    Point targets[4];
    int ntargets = 0;

    int k;
    Point n;

    // Find adjacent friendly blocks with exactly
    // two liberties before the move.
    FORALL_NEIGHBORS(pos, pt, k, n) {
        if (point_color(pos, n) == us &&
            block_nlibs(pos, point_block(pos, n)) == 2)
        {
            targets[ntargets++] = n;
        }
    }

    if (ntargets == 0)
        return 0;

    // Try the defensive move.
    char* ret = play_move(pos, pt);

    if (ret[0] != 0)
        return 0;  // Illegal move; position unchanged.

    int good = 0;

    // The newly played stone must belong to a
    // block with at least three liberties.
    if (block_nlibs(pos, point_block(pos, pt)) >= 3) {

        // Verify that one of the original weak blocks
        // has joined the resulting stronger block.
        for (int i = 0; i < ntargets; i++) {
            Point target = targets[i];

            if (point_color(pos, target) == us &&
                point_block(pos, target) == point_block(pos, pt))
            {
                good = 1;
                break;
            }
        }
    }

    undo_move(pos);

    return good;
}

// Returns 1 if the move captures enemy stones AND rescues
// at least one friendly block from atari.
//
// captured: number of enemy stones captured
// saved:    number of friendly stones rescued from atari
//
// The original position is restored before returning.

int is_rescuing_capture(
    Position* pos, Point move,
    int* captured, int* saved)
{
    *captured = 0;
    *saved = 0;

    if (point_color(pos, move) != EMPTY)
        return 0;

    Color us = board_color_to_play(pos);
    Color enemy = color_other(us);

    // 1. Identify enemy blocks captured by this move.
    Block captured_blocks[4];
    int ncaptured = 0;

    int k;
    Point n;

    FORALL_NEIGHBORS(pos, move, k, n) {
        if (point_color(pos, n) != enemy)
            continue;

        Block b = point_block(pos, n);

        if (block_nlibs(pos, b) != 1)
            continue;

        int duplicate = 0;

        for (int i = 0; i < ncaptured; i++) {
            if (captured_blocks[i] == b) {
                duplicate = 1;
                break;
            }
        }

        if (!duplicate) {
            captured_blocks[ncaptured++] = b;
            *captured += block_size(pos, b);
        }
    }

    if (*captured == 0)
        return 0;

    // 2. Remember friendly blocks currently in atari.
    // Use representative intersections because block IDs
    // may change after the move.

    Block seen[BOARDSIZE];
    Point representatives[BOARDSIZE];
    int sizes[BOARDSIZE];
    int nweak = 0;

    FORALL_POINTS(pos, pt) {
        if (point_color(pos, pt) != us)
            continue;

        Block b = point_block(pos, pt);

        if (block_nlibs(pos, b) != 1)
            continue;

        int duplicate = 0;

        for (int i = 0; i < nweak; i++) {
            if (seen[i] == b) {
                duplicate = 1;
                break;
            }
        }

        if (!duplicate) {
            seen[nweak] = b;
            representatives[nweak] = pt;
            sizes[nweak] = block_size(pos, b);
            nweak++;
        }
    }

    if (nweak == 0)
        return 0;

    // 3. Play the capture.
    char* ret = play_move(pos, move);

    if (ret[0] != 0) {
        *captured = 0;
        return 0;
    }

    // 4. Check whether the original endangered blocks
    // now have at least two liberties.

    for (int i = 0; i < nweak; i++) {
        Point pt = representatives[i];

        if (point_color(pos, pt) != us)
            continue;

        Block b = point_block(pos, pt);

        if (block_nlibs(pos, b) >= 2)
            *saved += sizes[i];
    }

    undo_move(pos);

    return *saved > 0;
}