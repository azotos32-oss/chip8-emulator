#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>
#include <unistd.h>
#include "timer.h"
#include <SDL3/SDL.h>


#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT WINDOW_WIDTH/2
#define PIXEL_SIZE WINDOW_WIDTH / 64
#define FRAME_HZ 60.0
#define CPU_HZ 700.0
#define TIMER_DT (1/60.0)
#define CPU_DT (1/CPU_HZ)
#define WAITING_FOR_PRESS 10


//https://wojlin.github.io/js-chip8/docs.html?
//https://johnearnest.github.io/Octo/docs/chip8ref.pdf
//https://github.com/kripod/chip8-roms?

const char* filename = "games/Chip8 Picture.ch8";


typedef struct {
    uint8_t memory[0x1000];
    uint16_t stack[16];

    uint8_t V[16]; 
    uint16_t I, PC; 

    uint8_t sp;

    bool keypad[16];
    bool display[32][64];

    uint8_t delayT, soundT;
} Chip8;



const uint8_t font[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, 
    0x20, 0x60, 0x20, 0x20, 0x70, 
    0xF0, 0x10, 0xF0, 0x80, 0xF0, 
    0xF0, 0x10, 0xF0, 0x10, 0xF0, 
    0x90, 0x90, 0xF0, 0x10, 0x10, 
    0xF0, 0x80, 0xF0, 0x10, 0xF0, 
    0xF0, 0x80, 0xF0, 0x90, 0xF0, 
    0xF0, 0x10, 0x20, 0x40, 0x40, 
    0xF0, 0x90, 0xF0, 0x90, 0xF0, 
    0xF0, 0x90, 0xF0, 0x10, 0xF0, 
    0xF0, 0x90, 0xF0, 0x90, 0x90, 
    0xE0, 0x90, 0xE0, 0x90, 0xE0, 
    0xF0, 0x80, 0x80, 0x80, 0xF0, 
    0xE0, 0x90, 0x90, 0x90, 0xE0, 
    0xF0, 0x80, 0xF0, 0x80, 0xF0, 
    0xF0, 0x80, 0xF0, 0x80, 0x80  
};


void initChip8(Chip8* c){
    memset(c, 0, sizeof(*c));
    memcpy(&c->memory[0x50], font, sizeof(font));
    c->PC = 0x200;
}

int loadROM(Chip8* c, const char* filename){
    FILE* f = fopen(filename,"rb");

    if (f == NULL) return -1;

    fseek(f,0,SEEK_END);
    long size = ftell(f);
    fseek(f,0,SEEK_SET);

    if (size > (0x1000 - 0x200)) {
        fclose(f);
        return -1;
    }

    fread(&c->memory[0x200], 1, size, f);
    fclose(f);

    return 0;
}

int printMemory(Chip8* c){
    FILE* f = fopen("1-chip8-logo.ch8","rb");

    if (f == NULL) return -1;

    fseek(f,0,SEEK_END);
    long size = ftell(f);
    fclose(f);

    for (int i = 0x200; i < 0x200+size; i++){
        printf("%02X\n", c->memory[i]);
    }
    return 0;
}

int printOpCodes(Chip8* c){
    FILE* f = fopen("1-chip8-logo.ch8","rb");

    if (f == NULL) return -1;

    fseek(f,0,SEEK_END);
    long size = ftell(f);
    fclose(f);

    for (int i = 0x200; i < 0x200+size; i+=2){
        printf("%04X\n", (c->memory[i] << 8) + c->memory[i+1]);
    }
    return 0;
}

uint8_t getHexDigit(uint16_t hexN, uint8_t index){
    index = 3-index;
    uint8_t digit = (hexN >> index*4) & 0xF;
    return digit;
}

int checkKeyPressed(Chip8* c){
    for (unsigned long i = 0; i < sizeof(c->keypad); ++i){
        if (c->keypad[i]) return i;
    }
    return -1;
}

int readOpCodes(Chip8* c, uint16_t opcode){ 
    uint8_t first = getHexDigit(opcode, 0);
    uint8_t x     = getHexDigit(opcode, 1);
    uint8_t y     = getHexDigit(opcode, 2);
    uint8_t last  = getHexDigit(opcode, 3);

    uint8_t NN    = opcode & 0xFF;
    uint16_t NNN  = opcode & 0xFFF;

    if (opcode == 0x00E0) { 
 
        memset(c->display, 0, sizeof(c->display)); 
        c->PC += 2; 
     
    } else if (opcode == 0x00EE) { 

        c->sp--;
        c->PC = c->stack[c->sp];
 
    } else if (first == 0x1) { 
 
        c->PC = NNN; 
 
    } else if (first == 0x2) { 

        c->stack[c->sp] = c->PC + 2;
        c->sp++;
        c->PC = NNN; 
 
    } else if (first == 0x3) { 
 
        if (c->V[x] == NN) c->PC += 2; 
        c->PC += 2; 
 
    } else if (first == 0x4) { 
 
        if (c->V[x] != NN) c->PC += 2; 
        c->PC += 2; 
 
    } else if (first == 0x5 && last == 0x0) { 
 
        if (c->V[x] == c->V[y]) c->PC += 2; 
        c->PC += 2; 
 
    } else if (first == 0x6) { 
 
        c->V[x] = NN; 
        c->PC += 2; 
 
    } else if (first == 0x7) { 
 
        c->V[x] += NN; 
        c->PC += 2; 
 
    } else if (first == 0x8 && last == 0x0) { 
 
        c->V[x] = c->V[y]; 
        c->PC += 2; 
 
    } else if (first == 0x8 && last == 0x1) { 
    
        c->V[x] = c->V[x] | c->V[y];
        c->PC += 2;

    } else if (first == 0x8 && last == 0x2) { 
    
        c->V[x] = c->V[x] & c->V[y];
        c->PC += 2;
        
    } else if (first == 0x8 && last == 0x3) { 
    
        c->V[x] = c->V[x] ^ c->V[y];
        c->PC += 2;
        
    } else if (first == 0x8 && last == 0x4) { 

        if (c->V[x] + c->V[y] > 255)
            c->V[0xF] = 1;
        else
            c->V[0xF] = 0;
        c->V[x] += c->V[y];
        c->PC += 2;
        
    } else if (first == 0x8 && last == 0x5) { 

        if (c->V[x] >= c->V[y])
            c->V[0xF] = 1;
        else
            c->V[0xF] = 0;
        c->V[x] -= c->V[y];
        c->PC += 2;
        
    } else if (first == 0x8 && last == 0x6) { 
        
        c->V[0xF] = c->V[x] & 0b1;
        c->V[x] >>= 1;
        c->PC += 2;
        
    } else if (first == 0x8 && last == 0x7) { 
        
        if (c->V[y] >= c->V[x])
            c->V[0xF] = 1;
        else
            c->V[0xF] = 0;
        c->V[x] = c->V[y] - c->V[x];
        c->PC += 2;
        
    } else if (first == 0x8 && last == 0xE) { 
    
        c->V[0xF] = (c->V[x] >> 7) & 1;
        c->V[x] <<= 1;
        c->PC += 2;
        
    } else if (first == 0x9 && last == 0x0) { 
 
        if (c->V[x] != c->V[y]) c->PC += 2; 
        c->PC += 2; 
 
    } else if (first == 0xA) { 
 
        c->I = NNN; 
        c->PC += 2; 
 
    } else if (first == 0xB) { 
 
        c->PC = NNN + c->V[0]; 
 
    } else if (first == 0xC) { 

        uint8_t random = rand() % 256;
        c->V[x] = random & NN; 
        c->PC += 2; 
 
    } else if (first == 0xD) {

        c->V[0xF] = 0;
        for (int a = 0; a < last; ++a) {
            uint8_t spriteByte = c->memory[c->I + a];
            for (int b = 0; b < 8; ++b) {
                uint8_t spriteBit = (spriteByte >> (7 - b)) & 1;
                if (spriteBit == 1) {
                    int screenY = (c->V[y] + a) % 32;
                    int screenX = (c->V[x] + b) % 64;
                    if (c->display[screenY][screenX] == 1) {
                        c->V[0xF] = 1;
                    }
                    c->display[screenY][screenX] ^= 1;
                }
            }
        }
        c->PC += 2;

    } else if (first == 0xE && NN == 0x9E) { 
    
        if (c->keypad[c->V[x]] == 1) c->PC += 2;
        c->PC += 2;
    } else if (first == 0xE && NN == 0xA1) { 
    
        if (c->keypad[c->V[x]] == 0) c->PC += 2;
        c->PC += 2;

    } else if (first == 0xF && NN == 0x07) { 
    
        c->V[x] = c->delayT;
        c->PC += 2;

    } else if (first == 0xF && NN == 0x0A) {
        int key = checkKeyPressed(c);
        if (key == -1) return WAITING_FOR_PRESS;
        c->V[x] = key;
        c->PC += 2;

    } else if (first == 0xF && NN == 0x15) { 
    
        c->delayT = c->V[x];
        c->PC += 2;

    } else if (first == 0xF && NN == 0x18) { 
    
        c->soundT = c->V[x];
        c->PC += 2;

    } else if (first == 0xF && NN == 0x1E) { 
    
        c->I += c->V[x];
        c->PC += 2;

    } else if (first == 0xF && NN == 0x29) { 
    
        c->I = 0x050 + (c->V[x] * 5);
        c->PC += 2;

    } else if (first == 0xF && NN == 0x33) { 
    
        c->memory[c->I]     = c->V[x] / 100;
        c->memory[c->I + 1] = (c->V[x] / 10) % 10;
        c->memory[c->I + 2] = c->V[x] % 10;
        c->PC += 2;

    } else if (first == 0xF && NN == 0x55) { 
    
        for (int a = 0; a <= x; ++a){
            c->memory[c->I+a] = c->V[a];
        }
        c->PC += 2;

    } else if (first == 0xF && NN == 0x65) { 
    
        for (int a = 0; a <= x; ++a){
           c->V[a] = c->memory[c->I+a] ;
        }
        c->PC += 2;

    } else {

        printf("Unknown opcode: %04X at PC: %03X\n", opcode, c->PC);
        return -1;
    }
    return 0;
}

int getOpCodes(Chip8* c){
    FILE* f = fopen("1-chip8-logo.ch8","rb");

    if (f == NULL) return -1;

    fseek(f,0,SEEK_END);
    long size = ftell(f);
    fclose(f);

    while (c->PC < 0x200+size){
        uint16_t opcode = (c->memory[c->PC] << 8) + c->memory[c->PC+1];
        printf("PC: 0x%03X\tOPCODE: %04X\n",c->PC, opcode);
        readOpCodes(c, opcode);
    }
    return 0;   
}

void mainLoop(Chip8* c8, Timer* t, Timer* cpuTimer) {
    
    stopTimer(cpuTimer);

    uint16_t instructions = getTicksElapsed(cpuTimer, CPU_DT);

    startTimer(cpuTimer);

    for (uint16_t i = 0; i < instructions; ++i) {
        uint16_t opcode = (c8->memory[c8->PC] << 8) + c8->memory[c8->PC+1];

        int result = readOpCodes(c8, opcode);
        if (result == WAITING_FOR_PRESS)
            break;
    }

    stopTimer(t);
    uint16_t elapsed_ticks = getTicksElapsed(t, TIMER_DT);
    startTimer(t);

    if (c8->soundT > 0){
        if (elapsed_ticks >= c8->soundT) c8->soundT = 0;
        else c8->soundT -= elapsed_ticks;
    }
    if (c8->delayT > 0){
        if (elapsed_ticks >= c8->delayT) c8->delayT = 0;
        else c8->delayT -= elapsed_ticks;
    }
}

void handleKeypadInput(Chip8* c, const bool* state){
    
    c->keypad[0x1] = state[SDL_SCANCODE_1];
    c->keypad[0x2] = state[SDL_SCANCODE_2];
    c->keypad[0x3] = state[SDL_SCANCODE_3];
    c->keypad[0xC] = state[SDL_SCANCODE_4];

    c->keypad[0x4] = state[SDL_SCANCODE_Q];
    c->keypad[0x5] = state[SDL_SCANCODE_W];
    c->keypad[0x6] = state[SDL_SCANCODE_E];
    c->keypad[0xD] = state[SDL_SCANCODE_R];

    c->keypad[0x7] = state[SDL_SCANCODE_A];
    c->keypad[0x8] = state[SDL_SCANCODE_S];
    c->keypad[0x9] = state[SDL_SCANCODE_D];
    c->keypad[0xE] = state[SDL_SCANCODE_F];

    c->keypad[0xA] = state[SDL_SCANCODE_Z];
    c->keypad[0x0] = state[SDL_SCANCODE_X];
    c->keypad[0xB] = state[SDL_SCANCODE_C];
    c->keypad[0xF] = state[SDL_SCANCODE_V];
}

int main(void)
{

    Chip8 c8;
    initChip8(&c8);
    if (loadROM(&c8, filename) != 0) {
        printf("ROM FAILED TO LOAD: %s\n", filename);
        return -1;
    }

    Timer t;
    initTimer(&t);
    startTimer(&t);

    Timer cpuTimer;
    initTimer(&cpuTimer);
    startTimer(&cpuTimer);

    srand(time(NULL));

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL could not initialize: %s", SDL_GetError());
        return -1;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;


    if (!SDL_CreateWindowAndRenderer(
            "CHIP-8",
            WINDOW_WIDTH,
            WINDOW_HEIGHT,
            SDL_WINDOW_RESIZABLE,
            &window,
            &renderer))
    {
        SDL_Log("Failed to create window/renderer: %s", SDL_GetError());
        SDL_Quit();
        return -1;
    }


    
    SDL_SetRenderLogicalPresentation(
        renderer,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX
    );




    bool running = true;
    SDL_Event event;

    SDL_FRect rect[32][64];

    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 64; ++x) {
            rect[y][x].x = PIXEL_SIZE * x;
            rect[y][x].y = PIXEL_SIZE * y;
            rect[y][x].w = PIXEL_SIZE;
            rect[y][x].h = PIXEL_SIZE;
        }
    }

    while (running) {

        mainLoop(&c8,&t,&cpuTimer);

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        const bool *state = SDL_GetKeyboardState(NULL);
        
        handleKeypadInput(&c8, state);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        

        for (int y = 0; y < 32; ++y) {
            for (int x = 0; x < 64; ++x) {

                if (c8.display[y][x] == 0)
                    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                else 
                    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);


                SDL_RenderFillRect(renderer, &rect[y][x]);
            }
        }

        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}