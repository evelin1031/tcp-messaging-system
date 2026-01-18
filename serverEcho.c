#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>

//[numéro du port] entre 40000 et 44000
//Ouvrir un tab (serveur)
//Taper "./serverEcho.out [numéro du port]"
//Ouvrir un autre tab (client)
//Taper "telnet localhost [numéro du port]"

void client_arrived(int sock){
    char buff[1024];
    ssize_t r;

    while((r=read(sock,buff,1023))>0){
        buff[r] = '\0';
        printf("Message reçu: %s",buff);

        char res[1050];
        snprintf(res,sizeof(res),"Tu as dit : %s",buff);
        write(sock,res,strlen(res));
    }

    close(sock);
}

void listen_port(int port_num){
    int s=socket(PF_INET6,SOCK_STREAM,0); //serveur

    if(s<0){
        perror("socket");exit(1);
    }

    struct sockaddr_in6 sin;
    memset(&sin,0,sizeof(sin));
    sin.sin6_family=PF_INET6;
    sin.sin6_port=htons(port_num);

    int optval = 1;
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&optval,sizeof(optval));
    
    int r=bind(s,(struct sockaddr *)&sin,sizeof(struct sockaddr_in6));
    if(r<0){
        perror("bind");close(s);exit(1);
    }
    
    r=listen(s,1024);
    if(r<0){
        perror("listen");close(s);exit(1);
    }
    printf("Attente du client\n");
    while(1){
        int sock2=accept(s,NULL,NULL); //client
        if (sock2<0) {
            perror("Erreur lors de l'acceptation du client\n");
            continue;
        }
        printf("Client connecté\n");
        client_arrived(sock2);
    }
    
    close(s);
}

int main(int argc,char *argv[]){
    if(argc!=2){
        printf("Erreur de syntaxe : ./fichier.out [port]\n");
        exit(EXIT_FAILURE);
    }

    int port = atoi(argv[1]);
    if(port<40000 || port>44000){
        fprintf(stderr, "Veuillez choisir un port entre 40000 et 44000\n");
        exit(EXIT_FAILURE);
    }
    
    signal(SIGPIPE,SIG_IGN);
    listen_port(port);

    return 0;
    
}
