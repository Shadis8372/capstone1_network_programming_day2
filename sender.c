#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/time.h>



// struct packet 전역 변수 선언
struct packet {
	unsigned int seq;
	bool isFinalPkt;
	int data_size;
	char data[4096];
};

struct packet send_pkt_var, receive_pkt_var;

int sd = 0;
struct sockaddr_in remote_addr;
int remote_addr_size = sizeof(remote_addr);

// packet 전달 함수
void send_pkt(int sig) {
	if (sig == SIGALRM) {	// alarm() 시간이 다 되어서 send_pkt() 함수가 호출된 경우
		fputs("Timeout\n", stdout);
	}
	int send_byte = sendto(sd, &send_pkt_var, sizeof(send_pkt_var), 0, (struct sockaddr*) &remote_addr, sizeof(remote_addr));
	printf("send packet seq [%d]\n", send_pkt_var.seq);
	
	alarm(1);
}

int main(int argc, char* argv[]) {
	struct timeval time;
	// 입력 확인
	if (argc != 3) {
		printf("Usage : %s <filename> <port>\n", argv[0]);
		exit(-1);
	}
	
	// UDP socket 생성
	sd = socket(PF_INET, SOCK_DGRAM, 0);
	if (sd == -1) {
		printf("socket() error\n");
		exit(-1);
	}
	
	// remote_addr 세팅
	memset(&remote_addr, 0, sizeof(remote_addr));
	remote_addr.sin_family = AF_INET;
	remote_addr.sin_addr.s_addr = inet_addr("192.168.10.3");
	remote_addr.sin_port = htons(atoi(argv[2]));
	
	// 선택한 파일 크기 구하기
	int file_size = 0;
	struct stat file_stat;
	char* file_name = argv[1];
	if (lstat(file_name, &file_stat) == -1) {	// 파일이 존재하지 않는 경우 프로그램 종료
		printf("There is no file name [%s]\n", argv[1]);
		exit(-1);
	}
	file_size = file_stat.st_size;
	printf("file size : %d\n", file_size);
	
	// timeout signal 정의
	signal(SIGALRM, send_pkt);
	
	double end_time = 0, start_time = 0;
	gettimeofday(&time, NULL);
	start_time = time.tv_sec*1000 + time.tv_usec/1000;
	
	// client에게 파일 이름 전달 (seq == 0)
	send_pkt_var.seq = 0;
	send_pkt_var.isFinalPkt = false;
	sprintf(send_pkt_var.data, "%s", file_name);
	printf("file_name : %s\n", send_pkt_var.data);
	send_pkt(0);
	
	// client의 ack 대기 (seq == 0)
	while(true) {
		recvfrom(sd, &send_pkt_var, sizeof(send_pkt_var), 0, (struct sockaddr *) &remote_addr, &remote_addr_size);
		if (send_pkt_var.seq == 0) {
			send_pkt_var.seq ++;
			break;
		}
	}
	
	// client에게 파일 전달 (seq >= 1)
	FILE* fp = fopen(file_name, "rb");
	char buf[4096] = "";
	int remained_file_size = file_size;
	
	while (true) {
		if (remained_file_size > 4096) {	// 송신해야 할 파일의 크기가 4096(buffer size)보다 큰 경우
			send_pkt_var.data_size = 4096;
		}
		else {	// 송신해야 할 파일의 크기가 4096(buffer size)보다 작은 경우
			send_pkt_var.data_size = remained_file_size;
		}
		
		fread(buf, 1, send_pkt_var.data_size, fp);
		remained_file_size -= send_pkt_var.data_size;
		
		if (remained_file_size == 0) {	// 마지막 pkt일 경우
			send_pkt_var.isFinalPkt = true;
		}
		
		for (int i = 0; i < send_pkt_var.data_size; i ++) {		// send_pkt_var.data에 데이터 옮기기
			send_pkt_var.data[i] = buf[i];
		}
		
		alarm(1);
		send_pkt(0);
		recvfrom(sd, &receive_pkt_var, sizeof(receive_pkt_var), 0, (struct sockaddr*) &remote_addr, &remote_addr_size);
		
		if (receive_pkt_var.seq == send_pkt_var.seq) {
			send_pkt_var.seq += 1;
		}
		

		
		if (send_pkt_var.isFinalPkt) {
			printf("모든 파일 송신 완료\n");
			gettimeofday(&time, NULL);
			end_time = time.tv_sec*1000 + time.tv_usec/1000;
			close(sd);
			fclose(fp);
			break;
		}
	}
	
	double total_time = end_time - start_time;
	
	printf("Total time : %lf\n", total_time);
	printf("Throughput : %lf Bps\n", (double)file_size / (total_time/1000));
	
	return 0;
}
