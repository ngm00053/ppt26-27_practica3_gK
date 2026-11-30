/*******************************************************
 * Protocolos de Transporte
 * Grado en Ingeniería Telemática
 * Dpto. de Ingeníería de Telecomunicación
 * Escuela Politécnia Superior de Linares
 * Universidad de Jaén
 *
 *******************************************************
 * Práctica 3
 *******************************************************
 * Fichero: cliente.c
 * Versión: 3.3
 * Curso: 2026/2027
 * Descripción: Cliente sencillo SMTP para IPv4 e IPv6
 * Autor: Juan Carlos Cuevas Martínez
 *
 ******************************************************
 * PONGA SU NOMBRE AQUÍ:
 * Estudiante 1:Nerea Gil Mora
 * Estudiante 2 [si lo hubiera]:
 *
 ******************************************************/
#include <stdio.h>		// Biblioteca estándar de entrada y salida
#include <ws2tcpip.h>	// Necesaria para las funciones IPv6
#include <conio.h>		// Biblioteca de entrada salida básica
#include <locale.h>		// Para establecer el idioma de la codificación de texto, números, etc.
#include "protocol.h"	// Declarar constantes y funciones de la práctica
#include <stdlib.h>

#pragma comment(lib, "Ws2_32.lib")//Inserta en la vinculación (linking) la biblioteca Ws2_32.lib



int main(int* argc, char* argv[])
{
	SOCKET sockfd;
	struct sockaddr* server_in = NULL;
	struct sockaddr_in server_in4;
	struct sockaddr_in6 server_in6;
	int address_size = sizeof(server_in4);
	char buffer_in[1024], buffer_out[4096], input[1024];   //in almacena datos recibidos del servidor y out el mensaje que vamos a mandar al servidor
	int received = 0, sent = 0;                            //input almacena lo que introduce el usuario por teclado
	int status;
	char option;
	int ipversion = AF_INET;//IPv4 por defecto
	char ipdest[256];
	char default_ip4[16] = "127.0.0.1";                    //loopback para permitir al equipo comunicarse consigo mismo
	char default_ip6[64] = "::1";
	int headers = 0;
	int sending = 0;

	WORD wVersionRequested;
	WSADATA wsaData;
	int err;

	//Inicialización de idioma
	setlocale(LC_ALL, "es_ES.UTF8");


	//Inicialización Windows sockets - SOLO WINDOWS
	wVersionRequested = MAKEWORD(1, 1);
	err = WSAStartup(wVersionRequested, &wsaData);

	if (err != 0) {
		printf("CLIENTE> ERROR: No se puede inicializar Windows Sockets\r\n");	
		return(1);
	}

	if (LOBYTE(wsaData.wVersion) != 1 || HIBYTE(wsaData.wVersion) != 1) {
		WSACleanup();
		return(0);
	}
	//Fin: Inicialización Windows sockets

	printf("**************\r\nCLIENTE SMTP SOBRE IPv4 o IPv6\r\n*************\r\n");

	do {
		printf("CLIENTE> ¿Qué versión de IP desea usar? 6 para IPv6, 4 para IPv4 [por defecto] ");
		gets_s(ipdest, sizeof(ipdest));       //Lee lo que escribe el usuario por teclado y lo almacena en ipdest

		if (strcmp(ipdest, "6") == 0) {                       
			//Si se introduce 6 se empleará IPv6
			ipversion = AF_INET6;
		}
		else { //Distinto de 6 se elige la versión IPv4
			ipversion = AF_INET;
		}

		sockfd = socket(ipversion, SOCK_STREAM, 0);     ///SOCKET Creates a TCP socket for the selected IP version.
		                                                //SOCKET Parameters:
		                                                //SOCKET - ipversion: address family (AF_INET for IPv4 or AF_INET6 for IPv6).
		                                                //SOCKET - SOCK_STREAM: creates a connection-oriented socket that uses a byte stream.
		                                                //SOCKET - 0: selects the default protocol for this socket type, in this case TCP.
		                                                //SOCKET Return value: a valid socket descriptor if the socket is created successfully,
		                                                //SOCKET or INVALID_SOCKET if an error occurs.

		if (sockfd == INVALID_SOCKET) {
			printf("CLIENTE> ERROR\r\n");
			WSACleanup();
			exit(-1);
		}
		else {
			printf("CLIENTE> Introduzca la IP destino (pulsar enter para IP por defecto): ");
			gets_s(ipdest, sizeof(ipdest));

			//Dirección por defecto según la familia
			if (strcmp(ipdest, "") == 0 && ipversion == AF_INET)
				strcpy_s(ipdest, sizeof(ipdest), default_ip4);

			if (strcmp(ipdest, "") == 0 && ipversion == AF_INET6)
				strcpy_s(ipdest, sizeof(ipdest), default_ip6);

			if (ipversion == AF_INET) {
				server_in4.sin_family = AF_INET;
				server_in4.sin_port = htons(TCP_SERVICE_PORT);
				inet_pton(ipversion, ipdest, &server_in4.sin_addr.s_addr);
				server_in = (struct sockaddr*) & server_in4;
				address_size = sizeof(server_in4);
			}

			if (ipversion == AF_INET6) {
				memset(&server_in6, 0, sizeof(server_in6));
				server_in6.sin6_family = AF_INET6;
				server_in6.sin6_port = htons(TCP_SERVICE_PORT);
				inet_pton(ipversion, ipdest, &server_in6.sin6_addr);
				server_in = (struct sockaddr*) & server_in6;
				address_size = sizeof(server_in6);
			}

			//Cada nueva conexión establece el estado incial en
			status = S_INIT;

			if (connect(sockfd, server_in, address_size) == 0) {//SOCKET Requests the establishment of a TCP connection with the server.
                                                                //SOCKET Parameters:
                                                                //SOCKET - sockfd: descriptor of the socket created previously.
                                                                //SOCKET - server_in: pointer to the structure containing the server IP address and port.
                                                                //SOCKET - address_size: size in bytes of the address structure.
                                                                //SOCKET Return value: 0 if the connection is established successfully,
                                                                //SOCKET or SOCKET_ERROR (-1) if an error occurs.
				printf("CLIENTE> CONEXION ESTABLECIDA CON %s:%d\r\n", ipdest, TCP_SERVICE_PORT);

				//Inicio de la máquina de estados
				do {
					switch (status) {
					case S_INIT:
						// Se recibe el mensaje de bienvenida
						break;
					case S_HELO:
						// establece la conexion de aplicacion 
						printf("CLIENTE> Introduzca el dominio (enter para salir): ");
						gets_s(input, sizeof(input));
						if (strlen(input) == 0) {
							sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", QUIT, CRLF);
							status = S_QUIT;
						}
						else {
							sprintf_s(buffer_out, sizeof(buffer_out), "%s %s%s", HELO, input, CRLF);
						}
						break;
					case S_MAIL:
						printf("CLIENTE> Introduzca el remitente (enter para salir): ");
						gets_s(input, sizeof(input));
						if (strlen(input) == 0) {
							sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", QUIT, CRLF);
							status = S_QUIT;
						}
						else
							sprintf_s(buffer_out, sizeof(buffer_out), "%s<%s>%s", MAIL, input, CRLF);
						break;

					case S_RCPT:
						printf("CLIENTE> Introduzca el destinatario (enter para salir): ");
						gets_s(input, sizeof(input));
						if (strlen(input) == 0) {
							sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", QUIT, CRLF);
							status = S_QUIT;
						}
						else {
							sprintf_s(buffer_out, sizeof(buffer_out), "%s<%s>%s", RCPT, input, CRLF);
						}
						break;

					case S_DATA:
						sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", DATA, CRLF);
						break;

					case S_WRITE:

						sending = 1;

						//TAREA 4: CONTROLAR SI SE HAN ENVIADO LAS CABECERAS

						if (headers == 0) {
							char subject[1024] = "";
							char to[1024] = "";
							char from[1024] = "";

							do {
								printf("CLIENTE> Introduzca el asunto: ");
								gets_s(subject, sizeof(subject));

								if (strlen(subject) > 989) {
									printf("CLIENTE> El asunto es demasiado largo. Intentelo de nuevo.\r\n");
								}
							} while (strlen(subject) > 989);



							do {
								printf("CLIENTE> Introduzca el remitente: ");
								gets_s(from, sizeof(from));

								if (strlen(from) > 992) {
									printf("CLIENTE> El remitente es demasiado largo. Intentelo de nuevo.\r\n");
								}
							} while (strlen(from) > 992);


							do {
								printf("CLIENTE> Introduzca el destinatario: ");
								gets_s(to, sizeof(to));

								if (strlen(to) > 994) {
									printf("CLIENTE> El destinatario es demasiado largo. Intentelo de nuevo.\r\n");
								}
							} while (strlen(to) > 994);


							// Construir las cabeceras y la línea vacía
							sprintf_s(buffer_out, sizeof(buffer_out), "Subject: %s%sFrom: %s%sTo: %s%s%s", subject, CRLF, from, CRLF, to, CRLF, CRLF);

							headers = 1;
						}
						else {
							do {
								printf("CLIENTE> Introduzca la línea del mensaje ('.' para terminar): ");
								gets_s(input, sizeof(input));

								if (strlen(input) > 998) {
									printf("CLIENTE> La linea es demasiado larga. Intentelo de nuevo.\r\n");
								}

							} while (strlen(input) > 998);

							// Enviar la línea introducida seguida de CRLF
							sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", input, CRLF);

							// Comprobar si el usuario ha terminado el mensaje
							if (strcmp(input, ".") == 0) {
								sending = 0;
							}
						}
						break;


					case S_RESET:
						// Reiniciar la transacción SMTP actual
						sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", RSET, CRLF);
						break;

					case S_QUIT:
						// Finalizar la sesión SMTP
						sprintf_s(buffer_out, sizeof(buffer_out), "%s%s", QUIT, CRLF);
						break;

					}

					
					
					

					if (status != S_INIT) {
						sent = send(sockfd, buffer_out, (int)strlen(buffer_out), 0);   //SOCKET Sends the PDU stored in buffer_out to the server through TCP.
                                                                                       //SOCKET Parameters:
                                                                                       //SOCKET - sockfd: descriptor of the socket connected to the server.
                                                                                       //SOCKET - buffer_out: buffer containing the message to be sent.
                                                                                       //SOCKET - strlen(buffer_out): number of bytes of the message to be sent.
                                                                                       //SOCKET - 0: flags; normal operation of send().
                                                                                       //SOCKET Return value: number of bytes sent if successful,
                                                                                       //SOCKET or SOCKET_ERROR (-1) if an error occurs.
						if (sent == SOCKET_ERROR) {
							printf("CLIENT> Error sending data: %d\r\n", WSAGetLastError());
							status = S_EXIT;
							continue;// La sentencia continue hace que la ejecución dentro de un
									 // bucle salte hasta la comprobación del mismo.
						}
					}

					if (sending == 0) {
						received = recv(sockfd, buffer_in, 512, 0);    //SOCKET Receives the response sent by the server through the TCP connection.
						//SOCKET Parameters:
						//SOCKET - sockfd: descriptor of the socket connected to the server.
						//SOCKET - buffer_in: buffer where the received data will be stored.
						//SOCKET - 512: maximum number of bytes that can be received in this call.
						//SOCKET - 0: flags; normal operation of recv().
						//SOCKET Return value: number of bytes received if successful,
						//SOCKET 0 if the server closes the connection in an orderly way,
						//SOCKET or SOCKET_ERROR (-1) if an error occurs.
						if (received <= 0) {
							DWORD error = WSAGetLastError();
							if (received < 0) {
								printf("CLIENTE> Error %d en la recepción de datos\r\n", error);
								status = S_EXIT;
							}
							else {
								printf("CLIENTE> Conexión con el servidor cerrada\r\n");
								status = S_EXIT;
							}
						}
						else {
							buffer_in[received] = 0x00;
							printf("%s", buffer_in);

							//Motor de transición de estados
							switch (status) {
							case S_INIT:
								if (strncmp(buffer_in, ST220, 3) == 0) {
									status = S_HELO;

								}
								break;
							case S_HELO:
								if (strncmp(buffer_in, ST250, 3) == 0) {
									status = S_MAIL;
								}
								else {
									printf("CLIENTE> El servidor no ha aceptado el comando HELO\r\n");
									status = S_QUIT;
								}
								break;
							case S_MAIL:
								if (strncmp(buffer_in, ST250, 3) == 0) {
									status = S_RCPT;
								}
								else {
									printf("CLIENTE> Remitente no aceptado por el servidor\r\n");
								}
								break;
							case S_RCPT:
								if (strncmp(buffer_in, ST250, 3) == 0) {

									printf("CLIENTE> ¿Desea añadir otro destinatario? (S/N): ");
									option = _getche();
									printf("\r\n");

									if (option == 's' || option == 'S') {
										status = S_RCPT;
									}
									else {
										printf("CLIENTE> ¿Desea enviar el correo o cancelar la transaccion? (E/C): ");
										option = _getche();
										printf("\r\n");

										if (option == 'c' || option == 'C') {
											status = S_RESET;
										}
										else {
											status = S_DATA;
										}
									}
								}
								else {
									printf("CLIENTE> Destinatario no aceptado\r\n");
									status = S_RCPT;
								}
								break;

							case S_DATA:
								if (strncmp(buffer_in, ST354, 3) == 0) {
									status = S_WRITE;
								}
								else {
									printf("CLIENTE> El servidor no ha aceptado el comando DATA\r\n");
									status = S_RESET;
								}
								break;


							case S_WRITE:
								if (strncmp(buffer_in, ST250, 3) == 0) {
									printf("CLIENTE> Correo enviado correctamente\r\n");
									headers = 0;
									status = S_MAIL;
								}
								else {
									printf("CLIENTE> El servidor no ha aceptado el correo\r\n");
									headers = 0;
									status = S_RESET;
								}
								break;

							case S_RESET:
								if (strncmp(buffer_in, ST250, 3) == 0) {
									printf("CLIENTE> Transaccion SMTP reiniciada correctamente\r\n");
									headers = 0;
									status = S_MAIL;
								}
								else {
									printf("CLIENTE> Error al reiniciar la transaccion SMTP\r\n");
									status = S_QUIT;
								}
								break;


							case S_QUIT:
								if (strncmp(buffer_in, ST221, 3) == 0) {
									printf("CLIENTE> Sesion SMTP finalizada correctamente\r\n");
								}
								else {
									printf("CLIENTE> Respuesta inesperada al comando QUIT\r\n");
								}
								status = S_EXIT;
								break;
							}


						}
					}
				} while (status != S_EXIT);
			}
			else {
				int error_code = WSAGetLastError();
				printf("CLIENT> ERROR CONNECTING TO %s:%d. Error %d\r\n",ipdest, TCP_SERVICE_PORT, error_code);
			}                
			if (closesocket(sockfd) == SOCKET_ERROR) {     //SOCKET Closes the socket used by the client.
                                                           //SOCKET Parameters:
                                                           //SOCKET - sockfd: descriptor of the socket to be closed.
                                                           //SOCKET Return value: 0 if the socket is closed successfully,
                                                           //SOCKET or SOCKET_ERROR (-1) if an error occurs.
				printf("CLIENT> Error closing the socket: %d\r\n", WSAGetLastError());
			}                     
		}
		printf("-----------------------\r\n\r\nCLIENTE> Volver a conectar (S/N)\r\n");
		option = _getche();

	} while (option != 'n' && option != 'N');

	WSACleanup();
	return(0);
}
