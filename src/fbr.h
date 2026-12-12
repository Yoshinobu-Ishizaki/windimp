#ifndef _FBR_H_
#define _FBR_H_

/*
 * Array representation of a mensur (df, db, r per segment), in mm.
 * Used by the 3D tools (law, wrap, wappen) through construct_r3d().
 * The functions that build and edit it live in zmensur.c.
 */
typedef struct {
    double df; /* data foward diameter */
    double db; /* data back diameter */
    double r;  /* length */
} fbr,*fbr_ptr;

struct fbrlist {
    unsigned int count;
    double len;
    fbr* data;
};

#endif /* _FBR_H_ */
