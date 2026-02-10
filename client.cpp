#include <iostream>
#include <vector>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

using namespace std;

void displayBoard(const string& gridStr, int playerXScore, int playerOScore, int ties, 
                  const string& message, const string& turnInfo) {
    system("clear");
    cout << "=== TIC-TAC-TOE CLIENT (Player O) ===\n" << endl;
    cout << gridStr << endl;
    cout << "\nSCORES: X (Server): " << playerXScore << " | O (Client): " << playerOScore << " | Ties: " << ties << endl;
    if(!message.empty()) {
        cout << "\n" << message << endl;
    }
    cout << "\n" << turnInfo << endl;
}

// Helper function to parse the grid string and update the board vector
void updateBoardFromString(vector<vector<int>>& board, const string& gridStr, int n) {
    // Reset board to -1 (empty)
    board.assign(n, vector<int>(n, -1));
    
    // Parse the grid string to extract X and O positions
    vector<string> lines;
    size_t start = 0;
    size_t end = 0;
    
    // Split by newline
    while ((end = gridStr.find('\n', start)) != string::npos) {
        string line = gridStr.substr(start, end - start);
        lines.push_back(line);
        start = end + 1;
    }
    
    int row = 0;
    for (const string& line : lines) {
        if (line.find('|') != string::npos || line.find('_') != string::npos || 
            line.find('X') != string::npos || line.find('O') != string::npos) {
            // This is a row with cells
            
            // Count cells in this row
            int col = 0;
            for (size_t i = 0; i < line.length() && col < n; i++) {
                if (line[i] == 'X') {
                    board[row][col] = 1;  // X is 1
                    // Skip to next cell
                    i += 2; // Skip 'X' and following characters until next cell
                    col++;
                } else if (line[i] == 'O') {
                    board[row][col] = 0;  // O is 0
                    // Skip to next cell
                    i += 2; // Skip 'O' and following characters until next cell
                    col++;
                } else if (line[i] == '_') {
                    board[row][col] = -1;  // Empty is -1
                    // Skip to next cell
                    i += 2; // Skip '_' and following characters until next cell
                    col++;
                }
            }
            row++;
        }
        
        if (row >= n) break;
    }
}

int main() {
    int clientSocket;
    struct sockaddr_in serverAddr;
    
    // Create socket
    clientSocket = ::socket(AF_INET, SOCK_STREAM, 0);
    if(clientSocket < 0) {
        cerr << "Error creating socket" << endl;
        return 1;
    }
    
    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    
    // Connect to server
    if(::connect(clientSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Error connecting to server" << endl;
        return 1;
    }
    
    cout << "Connected to server!" << endl;
    cout << "You are Player O. Server is Player X." << endl;
    cout << "Waiting for server to start the game..." << endl;
    
    bool gameActive = true;
    int n = 3;
    int playerXScore = 0, playerOScore = 0, ties = 0;
    vector<vector<int>> board; // Client's copy of the board
    
    while(gameActive) {
        char buffer[4096] = {0};
        int bytesRead = ::recv(clientSocket, buffer, sizeof(buffer), 0);
        
        if(bytesRead > 0) {
            string serverMsg(buffer);
            
            if(serverMsg.find("DIM:") == 0) {
                // Get board dimension
                n = stoi(serverMsg.substr(4));
                board.assign(n, vector<int>(n, -1));
                cout << "Starting new " << n << "x" << n << " game!" << endl;
                continue;
            }
            
            if(serverMsg.find("BOARD:") == 0) {
                // Parse the message
                size_t boardEnd = serverMsg.find("SCORES:");
                string gridStr = serverMsg.substr(6, boardEnd - 6);
                
                // Update client's board copy
                updateBoardFromString(board, gridStr, n);
                
                // Parse scores
                size_t scoresStart = boardEnd + 7;
                size_t xPos = serverMsg.find("X:", scoresStart);
                size_t oPos = serverMsg.find(":O:", xPos);
                size_t tPos = serverMsg.find(":T:", oPos);
                size_t msgPos = serverMsg.find(":MSG:", tPos);
                size_t turnPos = serverMsg.find(":TURN:", msgPos);
                
                playerXScore = stoi(serverMsg.substr(xPos + 2, oPos - (xPos + 2)));
                playerOScore = stoi(serverMsg.substr(oPos + 3, tPos - (oPos + 3)));
                ties = stoi(serverMsg.substr(tPos + 3, msgPos - (tPos + 3)));
                
                string message = serverMsg.substr(msgPos + 5, turnPos - (msgPos + 5));
                string turnIndicator = serverMsg.substr(turnPos + 6);
                
                string turnInfo;
                if(turnIndicator.find("PLAY") != string::npos) {
                    turnInfo = "Your turn (Player O)!";
                } 
                else if(turnIndicator.find("WAIT") != string::npos) {
                    turnInfo = "Waiting for Player X (Server)...";
                }
                else if(turnIndicator.find("GAME_OVER") != string::npos) {
                    turnInfo = "Game Over!";
                }
                
                // ALWAYS DISPLAY THE BOARD FIRST
                displayBoard(gridStr, playerXScore, playerOScore, ties, message, turnInfo);
                
                // Only then, if it's the client's turn, prompt for input
                if(turnIndicator.find("PLAY") != string::npos) {
                    // It's client's turn
                    int p, q;
                    int validMove = 0;
                    
                    while(!validMove) {
                        cout << "\nEnter row and column (1-" << n << "): ";
                        cin >> p >> q;
                        cin.ignore(1000, '\n');
                        
                        // Validate move
                        if((p >= 1 && p <= n) && (q >= 1 && q <= n)) {
                            // Check if cell is empty using client's board copy
                            if(board[p-1][q-1] == -1) {
                                // Send move to server
                                string moveMsg = "MOVE:" + to_string(p) + ":" + to_string(q) + ":O\n";
                                int bytesSent = ::send(clientSocket, moveMsg.c_str(), moveMsg.length(), 0);
                                if(bytesSent > 0) {
                                    validMove = 1;
                                }
                            } else {
                                cout << "Invalid move! Cell (" << p << "," << q << ") is already occupied!" << endl;
                                cout << "Please enter different coordinates." << endl;
                            }
                        } else {
                            cout << "Invalid input! Enter values between 1 and " << n << endl;
                        }
                    }
                }
            }
            else if(serverMsg.find("RESULT:") == 0) {
                size_t msgPos = serverMsg.find(":MSG:");
                string resultType = serverMsg.substr(7, msgPos - 7);
                string message = serverMsg.substr(msgPos + 5);
                
                if(resultType.find("X_WINS") != string::npos) {
                    cout << "\n" << message << endl;
                }
                else if(resultType.find("O_WINS") != string::npos) {
                    cout << "\n" << message << endl;
                }
                else if(resultType.find("TIE") != string::npos) {
                    cout << "\n" << message << endl;
                }
                
                // Wait for play again decision
                bytesRead = ::recv(clientSocket, buffer, sizeof(buffer), 0);
                if(bytesRead > 0) {
                    string playAgainMsg(buffer);
                    
                    if(playAgainMsg.find("PLAY_AGAIN:YES") != string::npos) {
                        cout << "\nServer wants to play again. Starting new game..." << endl;
                        sleep(2);
                    }
                    else if(playAgainMsg.find("PLAY_AGAIN:NO") != string::npos) {
                        gameActive = false;
                        
                        // Get final scores
                        bytesRead = ::recv(clientSocket, buffer, sizeof(buffer), 0);
                        if(bytesRead > 0) {
                            string finalScores(buffer);
                            if(finalScores.find("FINAL_SCORES:") == 0) {
                                size_t xPos = finalScores.find("X:");
                                size_t oPos = finalScores.find(":O:", xPos);
                                size_t tPos = finalScores.find(":T:", oPos);
                                
                                playerXScore = stoi(finalScores.substr(xPos + 2, oPos - (xPos + 2)));
                                playerOScore = stoi(finalScores.substr(oPos + 3, tPos - (oPos + 3)));
                                ties = stoi(finalScores.substr(tPos + 3));
                                
                                cout << "\nFinal Scores:" << endl;
                                cout << "X (Server): " << playerXScore << endl;
                                cout << "O (Client): " << playerOScore << endl;
                                cout << "Ties: " << ties << endl;
                            }
                        }
                        
                        cout << "\nGame over! Thanks for playing!" << endl;
                        break;
                    }
                }
            }
        }
    }
    
    close(clientSocket);
    return 0;
}