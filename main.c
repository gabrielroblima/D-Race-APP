#include <SDL2/SDL.h>
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <stdint.h>

#define SERVER "192.168.4.1"
#define SERVPORT 3333

typedef struct dataFrame {
    uint32_t buttons ;
    float left_joystick_x_axis ;
    float left_joystick_y_axis ;
    float right_joystick_x_axis ;
    float right_joystick_y_axis ;
    float LT ;
    float RT ;
} dataFrame_t ;

typedef struct telemetryFrame{
    uint16_t accel_x;
    uint16_t accel_y;
    uint16_t accel_z;
}telemetryFrame_t;

int main(int argc, char *argv[]) {
    // Initialize SDL2
    if (SDL_Init(SDL_INIT_JOYSTICK) < 0) {
        fprintf(stderr, "Error initializing SDL: %s\n", SDL_GetError());
        return 1;
    }

    // Verifica quantos joysticks estão conectados
    int numJoysticks = SDL_NumJoysticks();
    std::cout << "Número de joysticks conectados: " << numJoysticks << std::endl;

    if (numJoysticks < 1) {
        std::cerr << "Nenhum joystick conectado!" << std::endl;
        return 1;
    }
    
    // Abre o primeiro joystick
    SDL_Joystick* joystick = SDL_JoystickOpen(0);
    if (!joystick) {
        std::cerr << "Erro ao abrir o joystick: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    std::cout << "Joystick conectado: " << SDL_JoystickName(joystick) << std::endl;

    bool running = true;
    SDL_Event event;
    
    int sd;
    struct sockaddr_in serveraddr;
    struct hostent *hostp;
    char server[255];
    char buffer[100];
    int buflen = sizeof(buffer);
    int serveraddrlen = sizeof(serveraddr);

    // Create UDP socket
    if ((sd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("UDP Client - socket() error");
        exit(-1);
    } else {
        printf("UDP Client - socket() is OK!\n");
    }

    if (argc > 1) {
        strcpy(server, argv[1]);
    } else {
        printf("UDP Client - Using default hostname/IP!\n");
        strcpy(server, SERVER);
    }

    memset(&serveraddr, 0x00, sizeof(serveraddr));
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(SERVPORT);

    if ((serveraddr.sin_addr.s_addr = inet_addr(server)) == (unsigned long)INADDR_NONE) {
        hostp = gethostbyname(server);
        if (hostp == (struct hostent *)NULL) {
            printf("HOST NOT FOUND --> ");
            printf("h_errno = %d\n", h_errno);
            exit(-1);
        } else {
            printf("UDP Client - gethostname() of the server is OK...\n");
            printf("Connected to UDP server %s on port %d.\n", server, SERVPORT);
        }
        memcpy(&serveraddr.sin_addr, hostp->h_addr, sizeof(serveraddr.sin_addr));
    }


    while (running) {
      
        dataFrame_t controller;
        telemetryFrame_t telemetry;
        
        controller.buttons = 0;
        controller.left_joystick_x_axis = 0;
        controller.left_joystick_y_axis = 0;
        controller.right_joystick_x_axis = 0;
        controller.right_joystick_y_axis = 0;
        controller.LT = 0;
        controller.RT = 0;
        
        SDL_PollEvent(&event);
        if (event.type == SDL_QUIT) {
            running = false;
        }

        // Read buttons
        uint32_t buttons = 0;
        for (int i = 0; i < SDL_JoystickNumButtons(joystick); ++i) {
            if (SDL_JoystickGetButton(joystick, i)) {
                buttons |= (1 << i);
            }
        }
        
        // Read axes
        controller.buttons = buttons;
        controller.left_joystick_x_axis = SDL_JoystickGetAxis(joystick, 0) / 32768.0f;
        controller.left_joystick_y_axis = SDL_JoystickGetAxis(joystick, 1) / 32768.0f;
        controller.right_joystick_x_axis = SDL_JoystickGetAxis(joystick, 2) / 32768.0f;
        controller.right_joystick_y_axis = SDL_JoystickGetAxis(joystick, 3) / 32768.0f;
        controller.LT = SDL_JoystickGetAxis(joystick, 4) / 32768.0f;
        controller.RT = SDL_JoystickGetAxis(joystick, 5) / 32768.0f;

        // Prepare the packet as a string
        snprintf(buffer, sizeof(buffer), "%u %.2f %.2f %.2f %.2f %.2f %.2f", controller.buttons, controller.left_joystick_x_axis, controller.left_joystick_y_axis, controller.right_joystick_x_axis, controller.right_joystick_y_axis, controller.LT, controller.RT);
                 

        // Send the packet via UDP
      int rc = sendto(sd, (void*)&controller, sizeof(controller), 0, (struct sockaddr *)&serveraddr, sizeof(serveraddr));
        if (rc < 0) {
            perror("UDP Client - sendto() error");
            close(sd);
            exit(-1);
        } else {
            printf("Sent: %s\n", buffer);
        }

        // Wait for a reply from the server
        printf("Waiting for a reply from UDP server...\n");
        memset(buffer, 0x00, buflen);
        rc = recvfrom(sd, (void*)&telemetry, sizeof(telemetry), 0, (struct sockaddr *)&serveraddr, (socklen_t*)&serveraddrlen);
        if (rc < 0) {
            perror("UDP Client - recvfrom() error");
            close(sd);
            exit(-1);
        } else {
            snprintf(buffer, sizeof(buffer), "x:%u y:%u z:%u", telemetry.accel_x, telemetry.accel_y, telemetry.accel_z);
            printf("UDP client received the following: \"%s\"\n", buffer);
            printf("From port %d, address %s\n", ntohs(serveraddr.sin_port), inet_ntoa(serveraddr.sin_addr));
        }
        SDL_Delay(1);
    }

    // Cleanup
    SDL_JoystickClose(joystick);
    close(sd);
    SDL_Quit();

    return 0;
}

