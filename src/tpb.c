#include "queue.h"
#include "tpb.h"
#include <stdlib.h> /* Standard library functions */
#include <stdio.h>  /* Input/output functions */
#include <string.h>
#include <ctype.h>  /* Character type functions */


#define true 1
#define false 0

typedef int bool;

#define FRAME_NUMBER 10 /* Maximum number of frames in a game */

/* Accepted Tokens */
typedef enum {
    TOKEN_LITERAL, /* Numbers 0-9 */
    TOKEN_SPARE,   /* '/' symbol */
    TOKEN_STRIKE,  /* 'X' or 'x' symbol */
    TOKEN_GUTTER,  /* '-' symbol */
    TOKEN_FAULT    /* 'F' or 'f' symbol */
} Token;

typedef struct {
    Token token;
    char character;
    int lookahead;
    int pos;
} Lex;

typedef struct {
    Lex *slots[3]; 
    int count;    
} B_F_holder;

typedef enum {
    FT_FALSE = 0,
    FT_TRUE = 1
} FT_var;

/* Helper function prototypes */
static int token_pins(const Lex *current, const Lex *previous);
static int calculate_bonus(const B_F_holder frames[], int current_index, int rolls_to_lookahead);
static LinkedList *Final_score(const B_F_holder frames[], int count);
static FT_var parse_regular_frame(Queue *token_queue, B_F_holder *out_frame, int *err_position);
static FT_var parse_last_frame(Queue *token_queue, B_F_holder *out_frame);
static Queue *gather_tokens(const char *game_characters, int *err_position);
static FT_var parse_single_frame(Queue *token_queue, int frame_index, B_F_holder *out_frame, int *err_position);
static int frame_parsing(Queue *token_queue, B_F_holder frames[], int *err_position);
static int frame_check(const B_F_holder frames[], int count, int *err_position);

bool tokenization(char c, Lex *l);


void free_scoreboard(LinkedList *scoreboard) {
    Node *next = scoreboard->head;
    while (next != NULL) {
        free(next->data);
        next = next->next;
    }
    free_linked_list(scoreboard);
}


/*
This function performs the tokenization
Also this one is not in the tpb.h as it's not needed to be seen outside

The purpose of this function is that, given a character, it makes the 
corresponding token. The struct Lex l is where the values are stored
because the function returns true in case of success, false otherwise.
*/

bool tokenization(char c, Lex *l) {
    switch (c) {
        case 'x':
        case 'X':
            l->token = TOKEN_STRIKE;
            l->character = c;
            l->lookahead = 2;
            break;
        case 'f':
        case 'F':
            l->token = TOKEN_FAULT;
            l->character = c;
            l->lookahead = 0;
            break;
        case '-':
            l->token = TOKEN_GUTTER;
            l->character = c;
            l->lookahead = 0;
            break;
        case '/':
            l->token = TOKEN_SPARE;
            l->character = c;
            l->lookahead = 1;
            break;
        default:
            if (isdigit(c) && (c != '0')) {
                l->token = TOKEN_LITERAL;
                l->character = c;
                l->lookahead = 0;
            } else return false;
    }
    return true;
}

int get_token_value(const Lex *token, const Lex *prev_roll) {
    if (token != NULL) {
        if (token->token == TOKEN_STRIKE) {
            return 10;
        } else if (token->token == TOKEN_SPARE) {
            if (prev_roll != NULL) {
                return 10 - get_token_value(prev_roll, NULL);
            }
        } else if (token->token == TOKEN_LITERAL) {
            return token->character - '0';
        } else { 
            return 0;
        }
    }
    return -1; 
}




static int token_pins(const Lex *current, const Lex *previous) {
    if (!current) {
        return -1;
    }

    if (current->token == TOKEN_STRIKE) {
        return 10;
    } else if (current->token == TOKEN_SPARE) {
        return previous ? 10 - get_token_value(previous, NULL) : -1;
    } else if (current->token == TOKEN_LITERAL) {
        return current->character - '0';
    } else if (current->token == TOKEN_GUTTER || current->token == TOKEN_FAULT) {
        return 0;
    } else {
        return -1;
    }
}
static Queue *gather_tokens(const char *game_characters, int *err_position) {
    Queue *queue = initialise_queue();
    int i;
    for (i = 0; game_characters[i] != '\0'; i++) {
        Lex token;
        if (!tokenization(game_characters[i], &token)) {
            *err_position = i;
            free_queue(queue);
            return NULL;
        }
        push_queue(queue, &token, sizeof(Lex));
    }
    return queue;
}

static FT_var parse_regular_frame(Queue *token_queue, B_F_holder *out_frame, int *err_position) {
    Lex *token;

    token = (Lex *)pop_queue(token_queue);
    if (!token) {
        return FT_FALSE; 
    }
    out_frame->slots[0] = token;
    out_frame->count = 1;

    if (token->token == TOKEN_STRIKE) {
        return FT_TRUE; 
    }

    token = (Lex *)pop_queue(token_queue);
    if (!token) {
        return FT_FALSE; 
    }
    out_frame->slots[1] = token;
    out_frame->count = 2;

    if (token->token == TOKEN_STRIKE) {
        if (err_position) {
            *err_position = token->pos;
        }
        return FT_FALSE; 
    }

    return FT_TRUE;
}

static FT_var parse_last_frame(Queue *token_queue, B_F_holder *out_frame) {
    Lex *token;
    int roll_count = 0;

    while (roll_count < 3) {
        token = (Lex *)pop_queue(token_queue);
        if (!token) {
            break; 
        }
        out_frame->slots[roll_count++] = token;

        if (roll_count == 2 &&
            out_frame->slots[0]->token != TOKEN_STRIKE &&
            token->token != TOKEN_SPARE) {
            break;
        }
    }

    out_frame->count = roll_count;
    return FT_TRUE;
}

static FT_var parse_single_frame(Queue *token_queue, int frame_index, B_F_holder *out_frame, int *err_position) {
    if (!out_frame || !token_queue) {
        return FT_FALSE;
    }

    memset(out_frame, 0, sizeof(*out_frame));

    if (frame_index < 9) {
        return parse_regular_frame(token_queue, out_frame, err_position);
    } else {
        return parse_last_frame(token_queue, out_frame);
    }
}



static int frame_parsing(Queue *token_queue, B_F_holder frames[], int *err_position) {
    int current_frame;
    B_F_holder frame;
    int i;
    int total_frames_parsed = 0;

    current_frame = 0;

    while (current_frame < FRAME_NUMBER) {
        frame.count = 0;
        for (i = 0; i < 3; i++) {
            frame.slots[i] = NULL;
        }

        if (!parse_single_frame(token_queue, current_frame, &frame, err_position)) {
            break; 
        }

        frames[current_frame] = frame;

        current_frame++;
        total_frames_parsed++;
    }

    return total_frames_parsed;
}



static int frame_check(const B_F_holder frames[], int count, int *err_position) {
    int i,j,frame_pins;
    for ( i = 0; i < count; i++) {
        frame_pins = 0;
        for ( j = 0; j < frames[i].count; j++) {
            frame_pins += token_pins(frames[i].slots[j], NULL);
        }

        if (i < 9) {
            if (frame_pins > 10) {
                if (err_position) *err_position = i;
                return 0; 
            }
        } else if (i == 9) {
            if (frames[i].count == 2 && frame_pins > 10 && frames[i].slots[1]->token != TOKEN_SPARE) {
                if (err_position) *err_position = i;
                return 0; 
            }
            if (frames[i].count == 3 && frame_pins > 30) {
                if (err_position) *err_position = i;
                return 0; 
            }
        }

    }
    return 1; 
}

LinkedList *bowling_score_parser(const char *game_characters, int *err_position) {
    Queue *token_queue;
    char *metadata = NULL;
    B_F_holder frames[FRAME_NUMBER];
    int frame_count;
    LinkedList *scoreboard;

    if (err_position) {
        *err_position = -1;
    }

    if (!game_characters) {
        return NULL;
    }

    /* Tokenize input */
    token_queue = gather_tokens(game_characters, err_position);
    if (!token_queue) {
        return NULL; /* Error during tokenization */
    }

    /* Parse frames */
    memset(frames, 0, sizeof(frames));
    frame_count = frame_parsing(token_queue, frames, err_position);

    if (*err_position >= 0) {
        free_queue(token_queue);
        return NULL; /* Parsing error */
    }

    /* Validate frames */
    if (!frame_check(frames, frame_count, err_position)) {
        free_queue(token_queue);
        return NULL; /* Validation failed */
    }

    /* Create scoreboard linked list */
    scoreboard = Final_score(frames, frame_count);

    /* Add the game string metadata as the first node */
    if (scoreboard) {
        metadata = malloc(strlen(game_characters) + 1);
        if (metadata) {
            strcpy(metadata, game_characters);
            prepend_linked_list(scoreboard, metadata);
        }
    }

    /* Cleanup */
    free_queue(token_queue);
    return scoreboard;
}

static int calculate_bonus(const B_F_holder frames[], int current_index, int rolls_to_lookahead) {
    int bonus = 0;
    int next_frame_index = current_index + 1;
    int roll_index;

    while (rolls_to_lookahead > 0 && next_frame_index < FRAME_NUMBER) {
        for (roll_index = 0; roll_index < frames[next_frame_index].count && rolls_to_lookahead > 0; roll_index++) {
            bonus += token_pins(frames[next_frame_index].slots[roll_index],
                                roll_index > 0 ? frames[next_frame_index].slots[roll_index - 1] : NULL);
            rolls_to_lookahead--;
        }
        next_frame_index++;
    }


    return bonus;
}



static LinkedList *Final_score(const B_F_holder frames[], int frame_count) {
    LinkedList *scoreboard = initialise_linked_list();
    int cumulative_score = 0;
    int frame_score ;
    int is_strike ;
    int is_spare;
    int frame_index, roll_index;

    for (frame_index = 0; frame_index < frame_count; frame_index++) {
        Frame *current_frame = malloc(sizeof(Frame));
        frame_score = 0;
        is_strike = 0;
        is_spare = 0;

        memset(current_frame, 0, sizeof(Frame));

        for (roll_index = 0; roll_index < frames[frame_index].count; roll_index++) {
            current_frame->rolls[roll_index] = frames[frame_index].slots[roll_index]->character;
        }
        current_frame->n_rolls = frames[frame_index].count;

        if (frames[frame_index].count > 0) {
            frame_score += token_pins(frames[frame_index].slots[0], NULL);
            if (frames[frame_index].slots[0]->token == TOKEN_STRIKE) {
                is_strike = 1;
            }
        }

        if (frames[frame_index].count > 1) {
            if (frames[frame_index].slots[1]->token == TOKEN_SPARE) {
                frame_score = 10; 
                is_spare = 1;
            } else {
                frame_score += token_pins(frames[frame_index].slots[1], frames[frame_index].slots[0]);
            }
        }

        if (frame_index < 9) {
            if (is_strike) {
                frame_score += calculate_bonus(frames, frame_index, 2);
            } else if (is_spare) {
                frame_score += calculate_bonus(frames, frame_index, 1);
            }
        } else if (frame_index == 9) {
            frame_score = 0;
            for (roll_index = 0; roll_index < frames[frame_index].count; roll_index++) {
                frame_score += token_pins(frames[frame_index].slots[roll_index],
                                        roll_index > 0 ? frames[frame_index].slots[roll_index - 1] : NULL);
            }
        }


        cumulative_score += frame_score;
        current_frame->score = cumulative_score;

        append_linked_list(scoreboard, current_frame);
    }

    return scoreboard;
}

void print_scoreboard(LinkedList *scoreboard) {
    char *game_string;
    Node *current = scoreboard->head;
    Frame *frame;

    if (!scoreboard || !scoreboard->head) return;

    /* Extract and print the game string */
    game_string = (char *)current->data;
    printf("%s:", game_string); /* Print game string followed by colon */

    /* Move to aaa frame data */
    current = current->next;

    /* Print scores as space-separated values */
    while (current) {
        frame = (Frame *)current->data;
        printf(" %d", frame->score); /* Print cumulative scores */
        current = current->next;
    }

    /* End the line */
    printf("\n");
}













