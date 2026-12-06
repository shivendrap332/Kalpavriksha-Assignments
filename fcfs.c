#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#define TABLE 64
#define MAXP 128

typedef enum { READY, RUNNING, WAITING, TERMINATED, KILLED } State;

typedef struct PCB {
    char name[32];
    int pid, burst, io_start, io_dur;
    int executed, io_left, io_done, io_taken, completion;
    State state;
    struct PCB *hnext;
} PCB;

typedef struct Node {
    PCB *p;
    struct Node *next;
} Node;

typedef struct {
    Node *head, *tail;
} Queue;

typedef struct {
    int pid, time;
} Kill;

static PCB *table[TABLE];
static Queue ready, waiting, terminated;
static Kill kills[MAXP];
static int nkills, nprocs, nterm;

void put(PCB *p) {
    int h = p->pid % TABLE;
    p->hnext = table[h];
    table[h] = p;
}

PCB *get(int pid) {
    PCB *p = table[pid % TABLE];

    while (p != NULL) {
        if (p->pid == pid)
            return p;
        p = p->hnext;
    }
    return NULL;
}

void push(Queue *q, PCB *p) {
    Node *n = malloc(sizeof(Node));
    n->p = p;
    n->next = NULL;

    if (q->head == NULL)
        q->head = q->tail = n;
    else {
        q->tail->next = n;
        q->tail = n;
    }
}

PCB *pop(Queue *q) {
    if (q->head == NULL)
        return NULL;

    Node *n = q->head;
    PCB *p = n->p;
    q->head = n->next;

    if (q->head == NULL)
        q->tail = NULL;

    free(n);
    return p;
}

void unlink_pid(Queue *q, int pid) {
    Node *prev = NULL, *current = q->head;

    while (current != NULL) {
        if (current->p->pid == pid) {
            if (prev == NULL)
                q->head = current->next;
            else
                prev->next = current->next;

            if (q->tail == current)
                q->tail = prev;

            free(current);
            return;
        }

        prev = current;
        current = current->next;
    }
}

void finish(PCB *p, State s, int t) {
    p->state = s;
    p->completion = t;
    push(&terminated, p);
    nterm++;
}

void tick_wait(int t) {
    Node *prev = NULL, *current = waiting.head;

    while (current != NULL) {
        Node *next = current->next;
        PCB *p = current->p;

        p->io_done++;
        p->io_left--;

        if (p->io_left == 0) {
            if (prev == NULL)
                waiting.head = next;
            else
                prev->next = next;

            if (waiting.tail == current)
                waiting.tail = prev;

            free(current);
            p->state = READY;
            push(&ready, p);

            printf("t=%-3d %s finished I/O\n", t, p->name);
        } else {
            prev = current;
        }

        current = next;
    }
}

int main(void) {
    char tok[64];

    while (scanf("%63s", tok) == 1) {
        if (strcasecmp(tok, "kill") == 0) {
            scanf("%d %d", &kills[nkills].pid, &kills[nkills].time);
            nkills++;
        } else {
            PCB *p = calloc(1, sizeof(PCB));
            strncpy(p->name, tok, sizeof(p->name) - 1);

            scanf("%d %d %d %d", &p->pid, &p->burst,
                  &p->io_start, &p->io_dur);

            p->state = READY;
            put(p);
            push(&ready, p);
            nprocs++;
        }
    }

    PCB *run = NULL;
    int t = 0;

    while (nterm < nprocs) {
        for (int i = 0; i < nkills; i++) {
            if (kills[i].time != t)
                continue;

            PCB *p = get(kills[i].pid);

            if (p == NULL || p->state == TERMINATED || p->state == KILLED)
                continue;

            if (run == p)
                run = NULL;

            unlink_pid(&ready, p->pid);
            unlink_pid(&waiting, p->pid);
            finish(p, KILLED, t);

            printf("t=%-3d %s KILLED\n", t, p->name);
        }

        if (run == NULL) {
            run = pop(&ready);
            if (run != NULL)
                run->state = RUNNING;
        }

        if (run != NULL) {
            run->executed++;
            printf("t=%-3d RUN  %s (%d/%d)\n",
                   t, run->name, run->executed, run->burst);
        } else {
            printf("t=%-3d IDLE\n", t);
        }

#ifndef FAST
        sleep(1);
#endif

        t++;
        tick_wait(t);

        if (run == NULL)
            continue;

        if (run->executed == run->burst) {
            finish(run, TERMINATED, t);
            printf("t=%-3d %s terminated\n", t, run->name);
            run = NULL;
        } else if (run->io_start > 0 && run->io_dur > 0 &&
                   run->io_taken == 0 && run->executed == run->io_start) {
            run->io_taken = 1;
            run->io_left = run->io_dur;
            run->state = WAITING;
            push(&waiting, run);

            printf("t=%-3d %s starts I/O for %d\n",
                   t, run->name, run->io_dur);
            run = NULL;
        }
    }

    printf("\n%-s %-10s %-s %-5s %-11s %-8s %s\n",
           "PID", "Name", "Burst", "I/O",
           "Turnaround", "Waiting", "Status");

    PCB *p;
    while ((p = pop(&terminated)) != NULL) {
        if (p->state == KILLED)
            printf("%-5d %-s %-6d %-5d %-11s %-8s KILLED at %d\n",
                   p->pid, p->name, p->burst, p->io_dur, "-", "-", p->completion);
        else
            printf("%-5d %-10s %-6d %-5d %d %-8d OK\n",
                   p->pid, p->name, p->burst, p->io_dur,
                   p->completion, p->completion - p->executed);
    }

    return 0;
}