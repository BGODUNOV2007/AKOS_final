#include "udp.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc != 3) { dprintf(2,"Запуск: %s IPv4 порт\n",argv[0]); return 2; }
    int fd = client_open(argv[1],argv[2]);
    if (fd < 0) { perror("UDP"); return 1; }
    if (client_send("WATCH") < 0) return 1;
    char line[MAX_FRAME];
    int status;
    while ((status = client_receive(line,sizeof(line),-1)) == 1) {
        dprintf(1,"%s\n",line);
        if (!strncmp(line,"STOP ",5)) { client_confirm(); close(fd); return 0; }
        if (!strncmp(line,"ERROR ",6)) return 1;
    }
    if (status == -2) return 0;
    dprintf(2,"Связь с сервером потеряна\n");
    return 1;
}
