#include<Winsock2.h>
#include <vector>
#include <ws2tcpip.h>
#include<iostream>
#include<string>
#include<algorithm>
#pragma comment(lib, "ws2_32.lib")
using namespace std;
const int COUSTOMER_NUM = 4;
const int JANKEN_DRAW = -1;//あいこ
const int STONE_NUBER = 0;
const int SCISSOR_NUMBER = 1;
const int PAPER_NUMBER = 2;
int main()
{
	// WinSock2.2 初期化

	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
	{
		cout << "Error : WSAStartup" << endl;
		return 1;
	}
	cout << "Success : WSAStartup" << endl;

	// TCPリスンソケットの作成
	SOCKET listenSock = socket(AF_INET, SOCK_STREAM, 0);
	if (listenSock == INVALID_SOCKET)
	{
		cout << "Error : socket" << endl;
		return 1;
	}
	cout << "Success : socket" << endl;

	// ノンブロッキング設定
	unsigned long cmdarg = 0x01;
	ioctlsocket(listenSock, FIONBIO, &cmdarg);

	// 固定アドレスの割り当て
	SOCKADDR_IN bindSocketAddress;
	memset(&bindSocketAddress, 0, sizeof(bindSocketAddress));
	bindSocketAddress.sin_family = AF_INET;
	bindSocketAddress.sin_port = htons(58888);
	bindSocketAddress.sin_addr.s_addr = htonl(INADDR_ANY);

	if (bind(listenSock, (SOCKADDR*)&bindSocketAddress, sizeof(bindSocketAddress)) == SOCKET_ERROR)
	{
		cout << "Error : bind" << endl;
		return 1;
	}
	cout << "Success : bind" << endl;

	// リスン状態に設定
	if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR)
	{
		cout << "Error : listen" << endl;
		return 1;
	}
	cout << "Success : listen" << endl;

	// クライアントソケット管理
	vector<SOCKET> socks;
	vector<SOCKET>alreadySocks;
	SOCKADDR_IN clientAddr;
	int addressLength = sizeof(SOCKADDR_IN);
	int index = 0;
	//それぞれの手を出した人を覚えておく変数
	vector<SOCKET>Stone;//グーを出した人
	vector<SOCKET>Paper;//パーを出した人
	vector<SOCKET>Scissor;//チョキを出した人
	//勝ったときに進める数
	const int WIN_STONE = 3;
	const int WIN_SCISSOR = 6;
	const int WIN_PAPER = 6;
	const int LOSE = 0;
	int StoneCounter = 0;
	int PaperCounter = 0;
	int ScissorCounter = 0;
	//じゃんけんが行われたか
	bool DoneJanken = false;
	int disconected = 0;
	// メインループ
	while (1)
	{
		
		//各手の移動量
		int MoveStone = 0;
		int MoveScissor = 0;
		int MovePaper = 0;
		// 接続受け入れ
		if (socks.size() < COUSTOMER_NUM) {
			int tmpSock = accept(listenSock, (SOCKADDR*)&clientAddr, &addressLength);
			if (tmpSock > 0)
			{
				//もうすでに同じSockがあるかチェック
				ioctlsocket(tmpSock, FIONBIO, &cmdarg);
				socks.push_back(tmpSock);
				cout << "Player Entry." << endl;
			}
		}
		// 受信処理
		for (int i = 0; i < socks.size(); i++)
		{
			auto s = std::find(alreadySocks.begin(), alreadySocks.end(), socks[i]);
			char recvData=-1;
			int ret = recv(socks[i], (char*)&recvData, sizeof(recvData), 0);
			
			//ここでストリングでグー・チョキ・パーかをそれぞれのプレイヤーから受け取る
			// そして誰が何を出したかを覚えておく
			
			if (ret > 0)
			{
				if (recvData==STONE_NUBER)
				{
					StoneCounter++;
					Stone.push_back(socks[i]);
					alreadySocks.push_back(socks[i]);
					cout << "Add Stone" << endl;
				}
				else if (recvData ==SCISSOR_NUMBER)
				{
					ScissorCounter++;
					Scissor.push_back(socks[i]);
					alreadySocks.push_back(socks[i]);
					cout << "Add Scissor" << endl;
				}
				else if (recvData ==PAPER_NUMBER) {
					PaperCounter++;
					Paper.push_back(socks[i]);
					alreadySocks.push_back(socks[i]);
					cout << "Add Paper" << endl;
				}
				else {
					cout << "CANNOT discrimination hand" << endl;
				}
			}
			else {
				if (ret == 0 ||
					(ret == SOCKET_ERROR && WSAGetLastError() == WSAECONNRESET))
				{
					auto st = std::find(Stone.begin(), Stone.end(), socks[i]);
					auto sc= std::find(Scissor.begin(), Scissor.end(), socks[i]);
					auto pa= std::find(Paper.begin(), Paper.end(), socks[i]);
					if (st != Stone.end())
						Stone.erase(st);
					else if (sc != Scissor.end())
						Scissor.erase(sc);
					else if (pa != Paper.end())
						Paper.erase(pa);
					cout << "shutdown" << endl;
					shutdown(socks[i], SD_BOTH);
					closesocket(socks[i]);
					socks[i] = INVALID_SOCKET;;
					//cout << "Player Count:" << socks.size() - 1 << endl;
				}
			}

		}
		//全員が手を出したかチェック
		
		
	
		if ((Stone.size() + Scissor.size() + Paper.size() == socks.size())&&socks.size()>=2) {
			cout << "Stone Count:" << Stone.size() << endl;
			cout << "Scissor Count:" << Scissor.size() << endl;
			cout << "Paper Count:" << Paper.size() << endl;
			DoneJanken = true;
			//じゃんけんの勝敗判定
			if (Stone.size() > 0 && Scissor.size() > 0 && Paper.size() > 0)
			{
				//あいこ
				MoveStone = JANKEN_DRAW;
				MovePaper = JANKEN_DRAW;
				MoveScissor = JANKEN_DRAW;
				cout << "Draw" << endl;
			}
			else if (Stone.size() > 0 && Scissor.size() > 0 && Paper.size() <= 0)
			{
				//グー（Stone）が勝ち
				MoveStone = WIN_STONE;
				cout << "Stone Win" << endl;
			}
			else if (Stone.size() > 0 && Scissor.size() <= 0 && Paper.size() > 0)
			{
				//パーが勝ち
				MovePaper = WIN_PAPER;
				cout << "Papaer Win" << endl;
			}
			else if (Stone.size() <= 0 && Scissor.size() > 0 && Paper.size() > 0)
			{
				//チョキが勝ち
				MoveScissor = WIN_SCISSOR;
				cout << "Scissor Win" << endl;
			}
			//値を送信
			for (const auto& s : Stone)
			{
				int ret = send(s, (char*)&MoveStone, sizeof(MoveStone), 0);
				if (ret < 0)
					cout << "Error:Send" << endl;
			}
			for (const auto& p : Paper)
			{
				int ret = send(p, (char*)&MovePaper, sizeof(MovePaper), 0);
				if (ret < 0)
					cout << "Error:Send" << endl;
			}
			for (const auto& sc : Scissor)
			{
				int ret = send(sc, (char*)&MoveScissor, sizeof(MoveScissor), 0);
				if (ret < 0)
					cout << "Error:Send" << endl;
			}
		}
		//じゃんけんが行われた時だけ出された手をリセット
		if (DoneJanken) {
			cout << "Janken Done" << endl;
			Stone.clear();
			Scissor.clear();
			Paper.clear();
			alreadySocks.clear();
			StoneCounter = 0;
			ScissorCounter = 0;
			PaperCounter = 0;
			disconected = 0;
			DoneJanken = false;
			cout << "Initialize Check Scissor Count:" << Scissor.size() << endl;
			cout << "Initialize Check Paper Count:" << Paper.size() << endl;
			cout << "Initialize Check Stone Count:" << Stone.size() << endl;
		}
		// 切断されたソケットの削除
		auto isDisconnected = [](SOCKET sock) {

			if (sock == INVALID_SOCKET) {
				cout << "Player Leave" << endl;
			
				return true;
			}
			return false;
		};
		socks.erase(
			std::remove_if(socks.begin(), socks.end(),isDisconnected),
			socks.end());
	}
}