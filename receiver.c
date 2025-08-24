#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <signal.h>
#include <stdlib.h>
#include <stdbool.h>


int main() {
	int sd = 0;
	struct sockaddr_in my_addr, remote_addr;
	int my_addr_size = sizeof(my_addr), remote_addr_size = sizeof(remote_addr);
	
	// struct packet 선언
	struct packet {
		unsigned int seq;
		bool isFinalPkt;
		int data_size;
		char data[4096];
	};
	
	struct packet pkt;
	
	// UDP socket 생성
	sd = socket(PF_INET, SOCK_DGRAM, 0);
	if (sd == -1) {
		printf("socket() error\n");
		exit(-1);
	}
	
	// my_addr 주소 설정
	memset(&my_addr, 0, sizeof(my_addr));
	my_addr.sin_family = AF_INET;
	//my_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	my_addr.sin_addr.s_addr = inet_addr("192.168.10.3");
	my_addr.sin_port = 0;
	
	// socket 바인딩
	if (bind(sd, (struct sockaddr*) &my_addr, my_addr_size) == -1) {
		printf("bind error\n");
		exit(-1);
	}
	
	// 바인딩된 port 확인
	getsockname(sd, (struct sockaddr*) &my_addr, &my_addr_size);
	printf("Usage port : %d\n", ntohs(my_addr.sin_port));
	
	// remote_addr 초기화
	memset(&remote_addr, 0, sizeof(remote_addr));
	
	// sender가 송신한 file_name 수신
	char* file_name = "";
	
	recvfrom(sd, &pkt, sizeof(pkt), 0, (struct sockaddr*) &remote_addr, &remote_addr_size);
	
	file_name = pkt.data;
	printf("file name : %s\n", file_name);
	
	sendto(sd, &pkt, sizeof(pkt), 0, (struct sockaddr*) &remote_addr, sizeof(remote_addr));	// ACK 전송
	
	// FILE 포인터 초기화
	FILE* fp = fopen(file_name, "wb");
	
	// sender의 메시지 수신 and ACK 전송
	unsigned int prev_seq = 0;
	bool isFinalPkt = false;
	while(true) {
		recvfrom(sd, &pkt, sizeof(pkt), 0, (struct sockaddr*) &remote_addr, &remote_addr_size);
		
		printf("prev_seq : %d, pkt.seq : %d\n", prev_seq, pkt.seq);
		if (pkt.seq > prev_seq) {	// 정상적으로 다음 seq의 packet을 수신한 경우
			printf("receive packet seq [%d]\n", pkt.seq);
			fwrite(pkt.data, 1, pkt.data_size, fp);
			prev_seq = pkt.seq;
		}
		else {	// receiver가 보낸 ACK이 loss된 경우
			printf("ack [%d] loss\n", pkt.seq);
		}
		
		sendto(sd, &pkt, sizeof(pkt), 0, (struct sockaddr*) &remote_addr, sizeof(remote_addr));	// ACK 전송
		
		if (pkt.isFinalPkt) {		// 마지막 패킷을 받은 경우
			printf("모든 파일 수신 완료\n");
			fclose(fp);
			close(sd);
			break;
		}
	}
	
	return 0;
}
