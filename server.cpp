#include <iostream>
#include <vector>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

using namespace std;

int winner(vector<vector<int>>&a,int n) {
    for(int i=0;i<n;i++) {
        int count1=0,count2=0;
        for(int j=0;j<n;j++) {
            if(a[i][j]==1) {
                count1++;
            }
            else if(a[i][j]==0) {
                count2++;
            }
        }
        if(count1==n) {
            return 1;
        }
        else if(count2==n) {
            return 0;
        }
    }
    for(int i=0;i<n;i++) {
        int count1=0,count2=0;
        for(int j=0;j<n;j++) {
            if(a[j][i]==1) {
                count1++;
            }
            else if(a[j][i]==0) {
                count2++;
            }
        }
        if(count1==n) {
            return 1;
        }
        else if(count2==n) {
            return 0;
        }
    }
    int count1=0,count2=0;
    for(int i=0;i<n;i++) {
        if(a[i][i]==1) {
            count1++;
        }
        else if(a[i][i]==0) {
            count2++;
        }
        if(count1==n) {
            return 1;
        }
        else if(count2==n) {
            return 0;
        }
    }
    count1=0,count2=0;
    for(int i=0;i<n;i++) {
        if(a[i][n-i-1]==1) {
            count1++;
        }
        else if(a[i][n-i-1]==0) {
            count2++;
        }
        if(count1==n) {
            return 1;
        }
        else if(count2==n) {
            return 0;
        }
    }
    return 2;
}

string gridToString(vector<vector<int>>&a,int n) {
    string gridStr;
    for(int i=0;i<n;i++) {
        for(int j=0;j<n;j++) {
            if(a[i][j]==1)
                gridStr += " X ";
            else if(a[i][j] == 0)
                gridStr += " O ";
            else
                gridStr += " _ ";

            if(j!=n-1)
                gridStr += "|";
        }
        gridStr += "\n";
        if(i != n-1) {
            for(int k=0; k<n; k++)
                gridStr += "----";
            gridStr += "\n";
        }
    }
    return gridStr;
}

void sendToClient(int clientSocket, const string& message) {
    int bytesSent = ::send(clientSocket, message.c_str(), message.length(), 0);
    if(bytesSent < 0) {
        cerr << "Error sending data to client" << endl;
    }
}

void displayBoard(vector<vector<int>>&a, int n, int playerXScore, int playerOScore, int ties, int currentPlayer, bool showMove = false, int moveRow = -1, int moveCol = -1) {
    system("clear");
    cout << "=== TIC-TAC-TOE SERVER (Player X) ===\n" << endl;
    cout << gridToString(a, n);
    cout << "\nSCORES: X (Server): " << playerXScore << " | O (Client): " << playerOScore << " | Ties: " << ties << endl;
    
    if(showMove && moveRow != -1 && moveCol != -1) {
        cout << "\n[You placed X at (" << moveRow << "," << moveCol << ")]" << endl;
    }
    
    if(winner(a, n) == 2) {
        if(currentPlayer == 1)
            cout << "\nCurrent Turn: Player X (Server)" << endl;
        else
            cout << "\nWaiting for Player O (Client)..." << endl;
    }
}

int main() {
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addrSize = sizeof(clientAddr);
    
    // Create socket
    serverSocket = ::socket(AF_INET, SOCK_STREAM, 0);
    if(serverSocket < 0) {
        cerr << "Error creating socket" << endl;
        return 1;
    }
    
    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    
    // Reuse address to avoid "Address already in use" error
    int opt = 1;
    if(::setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        cerr << "Error setting socket options" << endl;
        close(serverSocket);
        return 1;
    }
    
    // Bind socket
    int bindResult = ::bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    if(bindResult < 0) {
        cerr << "Error binding socket" << endl;
        close(serverSocket);
        return 1;
    }
    
    // Listen for connections
    if(::listen(serverSocket, 1) < 0) {
        cerr << "Error listening on socket" << endl;
        close(serverSocket);
        return 1;
    }
    
    cout << "Server listening on port 8080..." << endl;
    cout << "Waiting for client to connect..." << endl;
    
    // Accept client connection
    clientSocket = ::accept(serverSocket, (struct sockaddr*)&clientAddr, &addrSize);
    if(clientSocket < 0) {
        cerr << "Error accepting connection" << endl;
        close(serverSocket);
        return 1;
    }
    
    cout << "Client connected!" << endl;
    
    int playerXScore = 0, playerOScore = 0, ties = 0;
    bool playAgain = true;
    
    while(playAgain) {
        int n;
        cout << "Enter the dimension of the board (3 for 3x3): ";
        cin >> n;
        
        // Clear input buffer
        cin.ignore(1000, '\n');
        
        // Send board dimension to client
        sendToClient(clientSocket, "DIM:" + to_string(n) + "\n");
        
        vector<vector<int>> a(n, vector<int>(n, -1));
        int start = 1; // Server (X) starts
        int moves = 0;
        
        displayBoard(a, n, playerXScore, playerOScore, ties, start);
        
        // Send initial board to client
        string initialBoard = "BOARD:" + gridToString(a, n) + 
                             "SCORES:X:" + to_string(playerXScore) + 
                             ":O:" + to_string(playerOScore) + 
                             ":T:" + to_string(ties) + 
                             ":MSG:Game started! Server (X) goes first.:TURN:WAIT\n";
        sendToClient(clientSocket, initialBoard);
        
        while(winner(a, n) == 2 && moves != n*n) {
            if(start == 1) { // Server's turn (X)
                int p, q;
                int checker = 0;
                while(!checker) {
                    cout << "\nPlayer X (Server), enter row and column (1-" << n << "): ";
                    cin >> p >> q;
                    
                    // Clear input buffer
                    cin.ignore(1000, '\n');
                    
                    if((p >= 1 && p <= n) && (q >= 1 && q <= n)) {
                        if(a[p-1][q-1] == -1) {
                            checker++;
                        } else {
                            cout << "Position already occupied! Try again." << endl;
                        }
                    } else {
                        cout << "Invalid position! Enter values between 1 and " << n << endl;
                    }
                }
                
                // Make the move
                a[p-1][q-1] = 1;
                moves++;
                
                // Show server's move on server terminal
                displayBoard(a, n, playerXScore, playerOScore, ties, start, true, p, q);
                
                // Immediately send updated board to client with server's move info
                string boardUpdate = "BOARD:" + gridToString(a, n) + 
                                    "SCORES:X:" + to_string(playerXScore) + 
                                    ":O:" + to_string(playerOScore) + 
                                    ":T:" + to_string(ties) + 
                                    ":MSG:Server placed X at (" + to_string(p) + "," + to_string(q) + "):TURN:PLAY\n";
                sendToClient(clientSocket, boardUpdate);
                
                // Switch to client's turn
                start = 0;
                
            } else { // Client's turn (O)
                cout << "\nWaiting for client's move..." << endl;
                
                // Receive move from client
                char buffer[1024] = {0};
                int bytesRead = ::recv(clientSocket, buffer, sizeof(buffer), 0);
                
                if(bytesRead > 0) {
                    string clientMsg(buffer);
                    
                    if(clientMsg.find("MOVE:") == 0) {
                        // Parse client's move
                        size_t pos1 = clientMsg.find(":");
                        size_t pos2 = clientMsg.find(":", pos1 + 1);
                        size_t pos3 = clientMsg.find(":", pos2 + 1);
                        
                        if(pos1 != string::npos && pos2 != string::npos && pos3 != string::npos) {
                            int p = stoi(clientMsg.substr(pos1 + 1, pos2 - pos1 - 1));
                            int q = stoi(clientMsg.substr(pos2 + 1, pos3 - pos2 - 1));
                            
                            if((p >= 1 && p <= n) && (q >= 1 && q <= n) && a[p-1][q-1] == -1) {
                                a[p-1][q-1] = 0;
                                moves++;
                                cout << "Client placed O at (" << p << "," << q << ")" << endl;
                                
                                // Update display and switch to server's turn
                                start = 1;
                                displayBoard(a, n, playerXScore, playerOScore, ties, start);
                                
                                // Send acknowledgment and updated board back to client
                                string ackBoard = "BOARD:" + gridToString(a, n) + 
                                                 "SCORES:X:" + to_string(playerXScore) + 
                                                 ":O:" + to_string(playerOScore) + 
                                                 ":T:" + to_string(ties) + 
                                                 ":MSG:You placed O at (" + to_string(p) + "," + to_string(q) + "):TURN:WAIT\n";
                                sendToClient(clientSocket, ackBoard);
                            }
                        }
                    }
                }
            }
        }
        
        // Game ended, check winner
        int result = winner(a, n);
        string resultMsg;
        
        if(result == 1) {
            resultMsg = "\nPlayer X (Server) wins this round!\n";
            playerXScore++;
            cout << resultMsg;
            sendToClient(clientSocket, "RESULT:X_WINS:MSG:Server wins this round!\n");
        } else if(result == 0) {
            resultMsg = "\nPlayer O (Client) wins this round!\n";
            playerOScore++;
            cout << resultMsg;
            sendToClient(clientSocket, "RESULT:O_WINS:MSG:You win! Congratulations!\n");
        } else {
            resultMsg = "\nIt's a tie!\n";
            ties++;
            cout << resultMsg;
            sendToClient(clientSocket, "RESULT:TIE:MSG:It's a tie!\n");
        }
        
        // Display final scores
        cout << "\nCurrent Scores:" << endl;
        cout << "X (Server): " << playerXScore << endl;
        cout << "O (Client): " << playerOScore << endl;
        cout << "Ties: " << ties << endl;
        
        // Send final board state
        string finalBoard = "BOARD:" + gridToString(a, n) + 
                           "SCORES:X:" + to_string(playerXScore) + 
                           ":O:" + to_string(playerOScore) + 
                           ":T:" + to_string(ties) + 
                           ":MSG:" + resultMsg + ":TURN:GAME_OVER\n";
        sendToClient(clientSocket, finalBoard);
        
        // Ask if play again
        char choice;
        cout << "\nPlay again? (y/n): ";
        cin >> choice;
        cin.ignore(1000, '\n');
        
        if(choice == 'y' || choice == 'Y') {
            playAgain = true;
            sendToClient(clientSocket, "PLAY_AGAIN:YES\n");
            cout << "\nStarting new game..." << endl;
        } else {
            playAgain = false;
            sendToClient(clientSocket, "PLAY_AGAIN:NO\n");
            
            // Send final scores
            sendToClient(clientSocket, "FINAL_SCORES:X:" + to_string(playerXScore) + 
                        ":O:" + to_string(playerOScore) + ":T:" + to_string(ties) + "\n");
            
            cout << "\nFinal Scores:" << endl;
            cout << "X (Server): " << playerXScore << endl;
            cout << "O (Client): " << playerOScore << endl;
            cout << "Ties: " << ties << endl;
            cout << "\nThanks for playing!" << endl;
            break;
        }
    }
    
    // Close sockets
    close(clientSocket);
    close(serverSocket);
    return 0;
}