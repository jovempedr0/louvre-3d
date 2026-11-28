/*
 * glut_compat.h
 * Inclui o GLUT do jeito certo em cada sistema.
 * No macOS o header fica em <GLUT/glut.h> e o OpenGL legado gera
 * avisos de "deprecated" que nao interessam aqui.
 */
#ifndef GLUT_COMPAT_H
#define GLUT_COMPAT_H

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#endif
