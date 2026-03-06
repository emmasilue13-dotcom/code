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
float sa, ca, sb, cb, sc, cc;

float cubeWidth = 20;
int width = 160, height = 44;
float zBuffer[160 * 44];
char buffer[160 * 44];
char prevBuffer[160 * 44];
char outputBuffer[(160 * 44) * 20];

int backgroundASCIICode = ' ';
int distanceFromCam = 100;
float K1 = 40;
float incrementSpeed = 0.6;

void calculateForSurface(float i, float j, float k, int ch) {
  float x = j * sa * sb * cc - k * ca * sb * cc + j * ca * sc + k * sa * sc + i * cb * cc;
  float y = j * ca * cc + k * sa * cc - j * sa * sb * sc + k * ca * sb * sc - i * cb * sc;
  float z = k * ca * cb - j * sa * cb + i * sb + distanceFromCam;

  float ooz = 1.0f / z;

  int xp = (int)(width / 2 + K1 * ooz * x * 2);
  int yp = (int)(height / 2 + K1 * ooz * y);

  int idx = xp + yp * width;
  if (idx >= 0 && idx < width * height) {
    if (ooz > zBuffer[idx]) {
      zBuffer[idx] = ooz;
      buffer[idx] = ch;
    }
  }
}

int main() {
#ifdef _WIN32
  HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD dwMode = 0;
  GetConsoleMode(hOut, &dwMode);
  SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  CONSOLE_CURSOR_INFO cursorInfo;
  GetConsoleCursorInfo(hOut, &cursorInfo);
  cursorInfo.bVisible = FALSE;
  SetConsoleCursorInfo(hOut, &cursorInfo);
#endif

  printf("\x1b[2J\x1b[?25l");
  memset(prevBuffer, 0, width * height);

  while (1) {
    memset(buffer, backgroundASCIICode, width * height);
    memset(zBuffer, 0, width * height * sizeof(float));

    sa = sin(A); ca = cos(A);
    sb = sin(B); cb = cos(B);
    sc = sin(C); cc = cos(C);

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

    int outIdx = 0;
    int lastRow = -1, lastCol = -1;

    for (int k = 0; k < width * height; k++) {
      if (buffer[k] != prevBuffer[k]) {
        int row = k / width;
        int col = k % width;

        if (row != lastRow || col != lastCol + 1) {
          outIdx += sprintf(outputBuffer + outIdx, "\x1b[%d;%dH", row + 1, col + 1);
        }
        outputBuffer[outIdx++] = buffer[k];
        lastRow = row;
        lastCol = col;
      }
    }

    memcpy(prevBuffer, buffer, width * height);

    if (outIdx > 0) {
      fwrite(outputBuffer, 1, outIdx, stdout);
      fflush(stdout);
    }

    /* Vitesse de rotation ralentie */
    A += 0.02f;
    B += 0.02f;
    C += 0.01f;

    /* Délai ajusté pour plus de stabilité (environ 40-50 FPS) */
    usleep(20000);
  }

  return 0;
}
