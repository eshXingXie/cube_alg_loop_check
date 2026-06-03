#include <stdio.h>
#include <stdbool.h>

/*

Orientation

Corner Orientation:

white/yellow face
	up/down 0
	left/right 1
	front/back 2

Edge Orientation

	oriented 0
	disoriented 1

=======================

Permutation

Corner

  0--1
3--2

  4--5
7--6

Edge

top
  --0--
 3---1
--2--

middle
  4---5
 -----
7---6

bottom
  --8--
 B---9
--A--

*/

#define co_up 0
#define co_right 1
#define co_front 2
typedef struct {
	char o;
	char p;
} corner_t;

typedef struct {
	char o;
	char p;
} edge_t;

typedef struct {
#define CSERR_NO_ERROR 0
#define CSERR_UNKNOWN_MOVE 1
	char error;
	corner_t corners[8];
	edge_t edges[12];
} cube_state_t;

corner_t corner_twist(corner_t corner, char perspective) {
	if (corner.o == perspective) {
		return corner;
	} else {
		return (corner_t) {
			.o = (co_up+co_right+co_front) - (corner.o+perspective), 
			.p = corner.p
		};
	}
}

static inline int mymod(int a, int b) {
	a%=b;
	while (a<0) a+=b;
	return a;
}

static unsigned long long move_count = 0;
cube_state_t turn(cube_state_t pstate, char move, bool inverse) {
	cube_state_t nstate = pstate;
	const char *corner_cycle;
	const char *edge_cycle;
	char corner_twist_perspective;
	bool edge_twist = false;
	
	switch (move) {
	case 'R':
		static const char r_corner_cycle[4] = {0x5,0x6,0x2,0x1};
		static const char r_edge_cycle[4] = {0x1,0x5,0x9,0x6};
		corner_cycle = r_corner_cycle;
		edge_cycle = r_edge_cycle;
		corner_twist_perspective = co_right;
		break;
	case 'U':
		static const char u_corner_cycle[4] = {0x0,0x1,0x2,0x3};
		static const char u_edge_cycle[4] = {0x0,0x1,0x2,0x3};
		corner_cycle = u_corner_cycle;
		edge_cycle = u_edge_cycle;
		corner_twist_perspective = co_up;
		break;
	case 'L':
		static const char l_corner_cycle[4] = {0x0,0x3,0x7,0x4};
		static const char l_edge_cycle[4] = {0x3,0x7,0xB,0x4};
		corner_cycle = l_corner_cycle;
		edge_cycle = l_edge_cycle;
		corner_twist_perspective = co_right;
		break;
	case 'D':
		static const char d_corner_cycle[4] = {0x4,0x7,0x6,0x5};
		static const char d_edge_cycle[4] = {0xB,0xA,0x9,0x8};
		corner_cycle = d_corner_cycle;
		edge_cycle = d_edge_cycle;
		corner_twist_perspective = co_up;
		break;
	case 'F':
		static const char f_corner_cycle[4] = {0x2,0x6,0x7,0x3};
		static const char f_edge_cycle[4] = {0x2,0x6,0xA,0x7};
		corner_cycle = f_corner_cycle;
		edge_cycle = f_edge_cycle;
		corner_twist_perspective = co_front;
		edge_twist = true;
		break;
	case 'B':
		static const char b_corner_cycle[4] = {0x0,0x4,0x5,0x1};
		static const char b_edge_cycle[4] = {0x0,0x4,0x8,0x5};
		corner_cycle = b_corner_cycle;
		edge_cycle = b_edge_cycle;
		corner_twist_perspective = co_front;
		edge_twist = true;
		break;
	default:
		nstate.error = CSERR_UNKNOWN_MOVE;
		return nstate;
	}
	
	int swap_src_incr = inverse ? 1 : -1;
	for (int i = 0; i < 4; i++) {
		nstate.corners[corner_cycle[i]] = 
			corner_twist(pstate.corners[corner_cycle[mymod(i+swap_src_incr, 4)]], corner_twist_perspective);
	}
	for (int i = 0; i < 4; i++) {
		nstate.edges[edge_cycle[i]] = pstate.edges[edge_cycle[mymod(i+swap_src_incr, 4)]];
		if (edge_twist) {
			nstate.edges[edge_cycle[i]].o++;
			nstate.edges[edge_cycle[i]].o %= 2;
		}
	}
	
	move_count++;
	
	return nstate;
}

#define poke() (*alg)
#define next() (*(++alg))
cube_state_t do_alg(cube_state_t cube_state, const char *alg) {
	while (poke()) {
		char move = poke();
		bool inverse = false;
		if (next() == '\'') {
			inverse = true;
			next();
		}
		cube_state = turn(cube_state, move, inverse);
		if (cube_state.error) {
			return cube_state;
		}
	}
	return cube_state;
}

bool cs_identical(cube_state_t a, cube_state_t b) {
	for (int i = 0; i < 8; i++) {
		if (a.corners[i].p != b.corners[i].p || 
			a.corners[i].o != b.corners[i].o) {
			return false;
		}
	}
	
	for (int i = 0; i < 12; i++) {
		if (a.edges[i].p != b.edges[i].p || 
			a.edges[i].o != b.edges[i].o) {
			return false;
		}
	}
	
	return true;
}

cube_state_t cs_init() {
	cube_state_t cs;
	for (int i = 0; i < 8; i++) {
		cs.corners[i].o = 0;
		cs.corners[i].p = i;
	}
	for (int i = 0; i < 12; i++) {
		cs.edges[i].o = 0;
		cs.edges[i].p = i;
	}
	return cs;
}

unsigned long long test_alg(const char *alg) {
	cube_state_t ics = cs_init();
	cube_state_t cs = ics;
	do{
		cs = do_alg(cs, alg);
	}while(!cs_identical(ics, cs) && !cs.error);
	if (cs.error) {
		fprintf(stderr, "Error, code: %d\n", cs.error);
	}
	unsigned long long _move_count = move_count;
	move_count = 0;
	return _move_count;
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		printf("usage: %s [alg]", argv[0]);
	}
	printf("%d\n", test_alg(argv[1]));
	return 0;
}
