// reject.c -- logic for rejecting moves

#include "hobot.h"

int is_rejected_in_tree(Position* pos, Point pt) {
    return is_rejected_by_height(pos, pt);
}

static inline int is_tengen(Position* pos, Point pt)
{
    int size = board_size(pos);

    if (size % 2 == 0)
        return 0;

    int row = pt / (N + 1) - (N - size);
    int col = pt % (N + 1);
    int center = size / 2 + 1;

    return row == center && col == center;
}

int is_rejected_in_playout(Position* pos, Point pt) {

    if (point_color(pos, pt) != EMPTY)
        return 1;

    return is_rejected_by_height(pos, pt);
}

int is_rejected_by_height(Position* pos, Point pt) {

    //if (is_tengen(pos, pt))
    //    return 0;

    int height = line_height(pt, board_size(pos));

    // low move and no stones nearby

    if (height < 2) {
        if (empty_area(pos, pt, 5))
            return 1;
    }

    // high move and no stones nearby

    if (height > 5) {
        if (empty_area(pos, pt, 5))
            return 1;
    }

    // a move on the 1st line needs either stones
    // of both colours in its remote vicinity
    // or any stone placed much closer

    if (height == 0 && empty_area(pos, pt, 3)) {
        Color color = board_color_to_play(pos);

        if (no_stones_of_color(pos, pt, 5, color))
            return 1;

        if (no_stones_of_color(pos, pt, 5, color_other(color)))
            return 1;
    }

    return 0;
}

