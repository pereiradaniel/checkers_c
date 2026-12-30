/* checkers.c - two-player console checkers (American rules).
 *
 * Board: board[row][col], where row 0 is rank 1 and col 0 is file 'a'.
 * Pieces: 'b' and 'w' are men, 'B' and 'W' are kings, '.' is empty.
 * Black starts at the bottom and moves first.
 */
/* HOW THE PROGRAM WORKS
 *
 * 1. main() sets up the board, then loops: draw it, let one player take
 *    a turn, switch players.
 * 2. take_turn() reads a move, rejects it until it is legal, applies it,
 *    and continues the turn if more jumps are available.
 * 3. legal() holds the movement rules. Every other rule check uses it,
 *    so the rules are written in only one place.
 * 4. The game ends when the player about to move has no legal move.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define SIZE 8

static char board[SIZE][SIZE];

/* Place the starting pieces: three rows each, dark squares only.
   "static" means a name is visible only within this file. */
static void setup(void)
{
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++) {
            int dark = (r + c) % 2 == 0;   /* pieces use dark squares only */
            board[r][c] = (dark && r < 3) ? 'b' : (dark && r > 4) ? 'w' : '.';
        }
}

/* Print the board. Rows are printed from 8 down to 1 so that
   Black's side appears at the bottom of the screen. */
static void draw(void)
{
    puts("\n    a b c d e f g h");
    for (int r = SIZE - 1; r >= 0; r--) {
        printf("  %d ", r + 1);
        for (int c = 0; c < SIZE; c++)
            printf("%c ", board[r][c]);
        printf("%d\n", r + 1);
    }
    puts("    a b c d e f g h\n");
}

/* Guards against reading or writing outside the array. */
static int on_board(int r, int c)
{
    return r >= 0 && r < SIZE && c >= 0 && c < SIZE;
}

/* Does this piece belong to player ('b' or 'w')? Lowercasing it
   lets men and kings be treated alike. */
static int owns(char piece, char player)
{
    return tolower((unsigned char)piece) == player;
}

/* Is this move legal? dist is 1 for a plain step, 2 for a jump.
   The caller guarantees that (r, c) holds one of player's pieces. */
static int legal(int r, int c, int tr, int tc, char player, int dist)
{
    if (!on_board(tr, tc) || board[tr][tc] != '.')
        return 0;
    if (abs(tr - r) != dist || abs(tc - c) != dist)
        return 0;

    /* Men only move forward; kings (uppercase) go both ways. */
    int forward = (player == 'b') ? 1 : -1;
    if (islower((unsigned char)board[r][c]) && (tr - r) * forward < 0)
        return 0;

    if (dist == 2) {   /* a jump must pass over an opponent */
        char mid = board[(r + tr) / 2][(c + tc) / 2];
        if (mid == '.' || owns(mid, player))
            return 0;
    }
    return 1;
}

/* Can the piece at (r, c) move the given distance in any direction? */
static int piece_can(int r, int c, char player, int dist)
{
    for (int dr = -dist; dr <= dist; dr += 2 * dist)
        for (int dc = -dist; dc <= dist; dc += 2 * dist)
            if (legal(r, c, r + dr, c + dc, player, dist))
                return 1;
    return 0;
}

/* Can any of the player's pieces move that distance? */
static int player_can(char player, int dist)
{
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (owns(board[r][c], player) && piece_can(r, c, player, dist))
                return 1;
    return 0;
}

/* Read a square such as "c3". Exits on "q" or end of input. */
static int read_square(int *r, int *c)
{
    char s[16];
    if (scanf("%15s", s) != 1 || s[0] == 'q') {
        puts("\nGoodbye.");
        exit(0);
    }
    /* Convert text to array indexes: 'a' becomes column 0 and
       '1' becomes row 0. A valid square is exactly two characters. */
    *c = tolower((unsigned char)s[0]) - 'a';
    *r = s[1] - '1';
    return s[1] != '\0' && s[2] == '\0' && on_board(*r, *c);
}

/* Move the piece, remove any captured piece, and crown if needed.
   Returns 1 if the piece was just crowned. */
static int apply(int r, int c, int tr, int tc)
{
    /* Lift the piece off its starting square. For a jump, the captured
       piece is at the midpoint of the start and destination. */
    char p = board[r][c];
    board[r][c] = '.';
    if (abs(tr - r) == 2)
        board[(r + tr) / 2][(c + tc) / 2] = '.';

    /* A man reaching the far row becomes a king (uppercase). */
    int crowned = (p == 'b' && tr == SIZE - 1) || (p == 'w' && tr == 0);
    board[tr][tc] = crowned ? (char)toupper((unsigned char)p) : p;
    return crowned;
}

static void take_turn(char player)
{
    /* (r, c) is the starting square and (tr, tc) the target square. */
    int r, c, tr, tc;
    int must_jump = player_can(player, 2);   /* captures are compulsory */
    int dist = must_jump ? 2 : 1;

    /* Keep asking until the player enters a legal move. Both squares are
       always read, so one bad entry doesn't leave the other behind.
       && stops at the first false test, so board[r][c] is only read
       once we know the coordinates are valid. */
    for (;;) {
        printf("%s to move%s: ", player == 'b' ? "Black (b)" : "White (w)",
               must_jump ? " (you must jump)" : "");
        int ok_from = read_square(&r, &c);
        int ok_to = read_square(&tr, &tc);
        if (ok_from && ok_to && owns(board[r][c], player)
            && legal(r, c, tr, tc, player, dist))
            break;
        puts("Illegal move. Example: c3 d4");
    }

    /* The loop above exits only with a legal move, so carry it out. */
    int crowned = apply(r, c, tr, tc);

    /* Multi-jump: the same piece keeps capturing. Crowning ends the turn. */
    while (must_jump && !crowned && piece_can(tr, tc, player, 2)) {
        r = tr;
        c = tc;
        draw();
        printf("Jump again from %c%d. Enter destination: ", 'a' + c, r + 1);
        while (!read_square(&tr, &tc) || !legal(r, c, tr, tc, player, 2))
            printf("Illegal jump. Enter destination: ");
        crowned = apply(r, c, tr, tc);
    }
}

int main(void)
{
    /* Tracks whose turn it is. */
    char player = 'b';

    setup();
    puts("CHECKERS - enter moves as: from to (e.g. c3 d4). Enter q to quit.");

    /* A player with no step and no jump (or no pieces) loses. */
    while (player_can(player, 1) || player_can(player, 2)) {
        draw();
        take_turn(player);
        player = (player == 'b') ? 'w' : 'b';
    }

    /* "player" is the one who is stuck, so the other one wins. */
    draw();
    printf("%s wins!\n", player == 'b' ? "White" : "Black");
    return 0;
}