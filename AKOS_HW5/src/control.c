#include "udp.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
    int id = 0;
    bool drop = argc == 6 && !strcmp(argv[3],"drop") && strlen(argv[4]) == 1 &&
                strchr("RWM",argv[4][0]) && number(argv[5],1,2147483647,&id);
    bool simple = argc == 4 && (!strcmp(argv[3],"list") || !strcmp(argv[3],"stop"));
    if (!drop && !simple) {
        dprintf(2,"Запуск: %s IPv4 порт list|stop|drop {R|W|M} ID\n",argv[0]); return 2;
    }
    int fd = client_open(argv[1],argv[2]);
    if (fd < 0) { perror("UDP"); return 1; }
    char line[MAX_FRAME];
    if (client_send("CONTROL") < 0 || client_receive(line,sizeof(line),-1) != 1 ||
        strcmp(line,"CONTROL_OK")) return 1;
    int rc = drop ? client_send("DROP %s %d",argv[4],id) :
                    client_send("%s",!strcmp(argv[3],"list") ? "LIST" : "STOP");
    if (rc < 0) return 1;
    while (client_receive(line,sizeof(line),-1) == 1) {
        dprintf(1,"%s\n",line);
        if (!strncmp(line,"ERROR ",6) || !strncmp(line,"STOP ",5)) {
            client_confirm();
            return 1;
        }
        if (!strcmp(line,"OK")) { client_confirm(); close(fd); return 0; }
    }
    return 1;
}
