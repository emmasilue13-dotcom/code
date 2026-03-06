#include <math.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
void usleep(__int64 usec) {
  HANDLE timer;
  LARGE_INTEGER ft;
  ft.QuadPart = -(10 * usec);
  timer = CreateWaitableTimer(NULL, TRUE, NULL);
  SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0);
  WaitForSingleObject(timer, INFINITE);
  CloseHandle(timer);
}
#endif

float A, B, C;

float cubeWidth = 20;
int width = 160, height = 44;
float zBuffer[160 * 44];
char buffer[160 * 44];

/* Double buffering : on garde l'état précédent pour ne redessiner que ce qui change */
char prevBuffer[160 * 44];

/* Buffer de sortie large pour regrouper tous les writes (séquences ANSI incluses) */
char outputBuffer[(160 * 44) * 16];

int backgroundASCIICode = ' ';
int distanceFromCam = 100;
float horizontalOffset;
float K1 = 40;

float incrementSpeed = 0.3;

float x, y, z;
float ooz;
int xp, yp;
int idx;

float calculateX(int i, int j, int k) {
  return j * sin(A) * sin(B) * cos(C) - k * cos(A) * sin(B) * cos(C) +
         j * cos(A) * sin(C) + k * sin(A) * sin(C) + i * cos(B) * cos(C);
}

float calculateY(int i, int j, int k) {
  return j * cos(A) * cos(C) + k * sin(A) * cos(C) -
         j * sin(A) * sin(B) * sin(C) + k * cos(A) * sin(B) * sin(C) -
         i * cos(B) * sin(C);
}

float calculateZ(int i, int j, int k) {
  return k * cos(A) * cos(B) - j * sin(A) * cos(B) + i * sin(B);
}

void calculateForSurface(float cubeX, float cubeY, float cubeZ, int ch) {
  x = calculateX(cubeX, cubeY, cubeZ);
  y = calculateY(cubeX, cubeY, cubeZ);
  z = calculateZ(cubeX, cubeY, cubeZ) + distanceFromCam;

  ooz = 1.0f / z;

  xp = (int)(width / 2 + horizontalOffset + K1 * ooz * x * 2);
  yp = (int)(height / 2 + K1 * ooz * y);

  idx = xp + yp * width;
  if (idx >= 0 && idx < width * height) {
    if (ooz > zBuffer[idx]) {
      zBuffer[idx] = ooz;
      buffer[idx] = ch;
    }
  }
}

int main() {
#ifdef _WIN32
  /* Active le support ANSI dans le terminal Windows */
  HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD dwMode = 0;
  GetConsoleMode(hOut, &dwMode);
  SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

  /* Cache le curseur pour éviter le clignotement */
  CONSOLE_CURSOR_INFO cursorInfo;
  GetConsoleCursorInfo(hOut, &cursorInfo);
  cursorInfo.bVisible = FALSE;
  SetConsoleCursorInfo(hOut, &cursorInfo);
#endif

  printf("\x1b[2J");   /* Clear screen */
  printf("\x1b[?25l"); /* Cache le curseur */

  /* Force le premier affichage complet en remplissant prevBuffer avec un caractère différent */
  memset(prevBuffer, 1, width * height);

  while (1) {
    memset(buffer, backgroundASCIICode, width * height);
    memset(zBuffer, 0, width * height * sizeof(float));

    /* === Cube unique centré === */
    cubeWidth = 20;
    horizontalOffset = 0;
    for (float cubeX = -cubeWidth; cubeX < cubeWidth; cubeX += incrementSpeed) {
      for (float cubeY = -cubeWidth; cubeY < cubeWidth; cubeY += incrementSpeed) {
        calculateForSurface(cubeX, cubeY, -cubeWidth, '@');
        calculateForSurface(cubeWidth, cubeY, cubeX, '$');
        calculateForSurface(-cubeWidth, cubeY, -cubeX, '~');
        calculateForSurface(-cubeX, cubeY, cubeWidth, '#');
        calculateForSurface(cubeX, -cubeWidth, -cubeY, ';');
        calculateForSurface(cubeX, cubeWidth, cubeY, '+');
      }
    }

    /* === Rendu par diff (double buffering) : seuls les pixels modifiés sont réécrits === */
    int outIdx = 0;
    int lastRow = -1, lastCol = -1;

    for (int k = 0; k < width * height; k++) {
      if (buffer[k] != prevBuffer[k]) {
        int row = k / width;
        int col = k % width;

        /* On se déplace uniquement si la position a changé */
        if (row != lastRow || col != lastCol + 1) {
          /* Séquence ANSI \x1b[row+1;col+1H pour positionner le curseur */
          outIdx += sprintf(outputBuffer + outIdx, "\x1b[%d;%dH", row + 1, col + 1);
        }

        outputBuffer[outIdx++] = buffer[k];
        lastRow = row;
        lastCol = col;
      }
    }

    /* Copie le buffer courant dans le buffer précédent pour la prochaine frame */
    memcpy(prevBuffer, buffer, width * height);

    if (outIdx > 0) {
      fwrite(outputBuffer, 1, outIdx, stdout);
      fflush(stdout);
    }

    /* Vitesse de rotation moyenne */
    A += 0.05f;
    B += 0.05f;
    C += 0.01f;

    usleep(16000); /* ~60 FPS cible */
  }

  printf("\x1b[?25h"); /* Réaffiche le curseur à la sortie */
  return 0;
}
