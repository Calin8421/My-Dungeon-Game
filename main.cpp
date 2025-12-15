#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string.h>
#include <cstdlib>
#include <ctime>
#include <fstream>

//Create a class called Server, which generates a random dungeon map and serializes it to a file.
//Then, create a Client class, which deserializes the map, displays it and allows the player to move inside it.
//A dungeon is a 2D grid containing : "#" - wall, "." - floor, "P" - player's position, "T" - treasure, "M" - monster.
//The player wins when he reaches the treasure, and dies if he walks into a monster.
//Optional : ensure there is a path from the start position(1, 1) to the treasure.


//todo: make treasure appear when you are close
enum mapComp {FLOOR=0, WALL, PLAYER, TREASURE, MONSTER};
enum difficulties { DRAW = 0, EASY = 800, HARD = 700};
class Server
{
private:
	int width;
	int height;
	int monsterCount;
	int** grid=nullptr;
	difficulties difficulty;

	void createMap(int w, int h)
	{
		width = w;
		height = h;
		grid = new int* [width];
		for (int i = 0; i < width; i++)
		{
			grid[i] = new int[height];
		}
	}

	char cellToChar(int cell)
	{
		switch (cell)
		{
		case FLOOR: return '.';
		case WALL: return '#';
		case PLAYER: return 'P';
		case TREASURE: return 'T';
		case MONSTER: return 'M';
		default: return '?';
		}
	}



	void freeMap()
	{
		if (grid)
		{
			for (int i = 0; i < width; i++)
			{
				delete[] grid[i];
				grid[i] = nullptr;
			}
			delete[] grid;
			grid = nullptr;
		}
	}


	void generateMap()
	{
		for (int y = 0; y < height; y++)
		{
			for (int x = 0; x < width; x++)
			{
				if (x == 0 || y == 0 || y == height - 1 || x == width - 1)
				{
					grid[x][y] = WALL;
				}
				else
				{
					if (rand() % 1000 < difficulty)
					{
						grid[x][y] = FLOOR;
					}
					else
					{
						grid[x][y] = WALL;
					}
				}
			}
		}

	}
	void sprinkleMonsters(const int n) {
		int floors=0;
		int nrMonsters=n;
		for (int i = 0; i < width; i++)
		{
			for (int j = 0; j < height; j++)
			{
				if (grid[i][j] == FLOOR) floors++;
			}
		}
	
		if (!(nrMonsters > 0 && nrMonsters < ((height - 2) * (width - 2))))
		{
			nrMonsters = floors / 6;
		}
		while (nrMonsters != 0)
		{
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					if (grid[x][y] == FLOOR && nrMonsters > 0 && rand()%100 < 1 &&
						!(grid[x][y+1] == WALL && grid[x][y-1]==WALL && grid[x+1][y] == WALL && grid[x - 1][y] == WALL))
					{
						grid[x][y] = MONSTER;
						nrMonsters--;
					}
				}
			}
		}
		
	}
	void carvePath(const int xx, const int yy)
	{
		int tx;
		int ty;
		if (xx > 1 && yy > 1 && xx < width - 1 && yy < height - 1)
		{
			tx = xx;
			ty = yy;
			;
		}
		else
		{
			tx = width / 2;
			ty = height / 2;

		}

		int x = 1;
		int y = 1;
		grid[x][y] = FLOOR;
		for (y; y < ty / 2; y++)
		{
			grid[x][y] = FLOOR;
		}
		for (x; x < tx / 2; x++)
		{
			grid[x][y] = FLOOR;
		}
		for (y; y < ty; y++)
		{
			grid[x][y] = FLOOR;
		}
		for (x; x < tx; x++)
		{
			grid[x][y] = FLOOR;
		}
		grid[tx][ty] = TREASURE;
	}

	

public:
	Server()
	{
		this->width = 0;
		this->height = 0;
		this->monsterCount = 0;
		this->difficulty = EASY;
		grid = nullptr;
	}

	Server(const int w, const int h, const int monsters, const difficulties difficulty)
	{
		this->difficulty = difficulty;
		if (w < 5)
		{
			this->width = 5;
		}
		else
		{
			this->width = w;
		}
		if (h < 5)
		{
			this->height = 5;
		}
		else
		{
			this->height = h;
		}
		
	

		this->monsterCount = monsters;
		createMap(this->width, this->height);
		generateMap();
		if (this->monsterCount != 0)
		{
			sprinkleMonsters(this->monsterCount);
		}
		
		carvePath(1 + rand() % (width - 2) , 1 + rand() % (height - 2));

	}

	void display()
	{
		for (int y = 0; y < this->height; y++)
		{
			for (int x = 0; x < this->width; x++)
			{
				std::cout << cellToChar(grid[x][y]);
			}
			std::cout << std::endl;
		}
	}

	

	void serialize(std::ofstream& ofs) const {

		ofs.write((char*)&this->width, sizeof(int));
		ofs.write((char*)&this->height, sizeof(int));


		for (int i = 0; i < this->width; i++)
		{
			ofs.write((char*)this->grid[i], this->height * sizeof(int));
		}
		
	}

	bool unloadMap()
	{
		std::ofstream ofs("dungeon.bin", std::ios::out | std::ios::binary | std::ios::trunc);
		if (!ofs.is_open())
		{
			return false;
		}
		serialize(ofs);
		ofs.close();
		return true;
	}


	~Server()
	{
		freeMap();
	}
};

class Client
{
private:
	int width = 0;
	int height = 0;
	int** grid = nullptr;
	bool gameOver = false;
	bool win = false;
	int px = 1;
	int py = 1;

	void freeMap()
	{
		if (grid)
		{
			for (int i = 0; i < width; i++)
			{
				delete[] grid[i];
				grid[i] = nullptr;
			}
			delete[] grid;
			grid = nullptr;
		}
	}

	void createMap(int w, int h)
	{
		width = w;
		height = h;
		grid = new int* [width];
		for (int i = 0; i < width; i++)
		{
			grid[i] = new int[height];
		}
	}

	char cellToChar(int cell)
	{
		switch (cell)
		{
		case FLOOR: return '.';
		case WALL: return '#';
		case PLAYER: return 'P';
		case TREASURE: return 'T';
		case MONSTER: return 'M';
		default: return '?';
		}
	}

public:
	Client()
	{
		
	}
	void deserialize(std::ifstream& ifs)
	{
		ifs.read((char*)&this->width, sizeof(int));
		ifs.read((char*)&this->height, sizeof(int));
		
		freeMap();
		createMap(this->width, this->height);
		for (int i = 0; i < this->width; i++)
		{
			ifs.read((char*)this->grid[i], this->height * sizeof(int));
		}
	}

	bool loadMap()
	{
		std::ifstream ifs("dungeon.bin", std::ios::binary);
		if (!ifs.is_open())
		{
			return false;
		}
		deserialize(ifs);
		ifs.close();
		return true;
	}

	void display()
	{
		for (int y = 0; y < this->height; y++)
		{
			for (int x = 0; x < this->width; x++)
			{
				if (x == px && y == py)
				{
					std::cout << cellToChar(PLAYER);
				}
				else
				{
					std::cout << cellToChar(grid[x][y]);
				}
				
			}
			std::cout << std::endl;
		}
	}

	void movePlayer(const char c)
	{
		if (this->gameOver)
			return;
		int dirx = 0; 
		int diry = 0;
		switch (c)
		{
		case 'W': case 'w': diry = -1; break;
		case 'S': case 's': diry = 1; break;
		case 'A': case 'a': dirx = -1; break;
		case 'D': case 'd': dirx = 1; break;
		default: return;
		}

		int nextx = this->px + dirx;
		int nexty = this->py + diry;
		if (nextx < 0 || nextx == this->width || nexty < 0 || nexty == this->height) return;
		
		int target = this->grid[nextx][nexty];

		if (target == WALL)
		{
			std::cout << "YOU HIT A WALL!" << std::endl;
			return;
		}
		if (target == MONSTER)
		{
			std::cout << "YOU FOUND A MONSTER! :(" << std::endl;
			this->px = nextx;
			this->py = nexty;
			this->gameOver = true;
			
			return;
		}
		if (target == TREASURE)
		{
			std::cout << "YOU FOUND THE TREASURE! :)" << std::endl;
			px = nextx;
			py = nexty;
			this->gameOver = true;
			this->win = true;
			return;
		}
		px = nextx;
		py = nexty;

	}

	void run()
	{
		char c;
		
		while (true)
		{
			system("cls");
			std::cout << "Controls: W/A/S/D then Enter. Q to quit" << std::endl;
			display();
			if (gameOver)
			{
				if (win)
				{
					std::cout << "YOU WIN!" << std::endl;
				}
				else
				{
					std::cout << "YOU DIED!" << std::endl;
				}
				return;
			}
			std::cout << "Move: ";
			std::cin >> c;
			if (c == 'q' || c == 'Q')
			{
				std::cout << "Exiting.." << std::endl;
				return;
			}
			movePlayer(c);
		}
	}

	~Client()
	{
		freeMap();
	}

};

int main()
{
	std::cout << "Very dark(probably) sleeping monsters dungeon with questionable treasure... game!" << std::endl;
	srand((unsigned)time(nullptr));
	int w, h, d, m;
	difficulties diff;
	std::cout << "Input map width: ";
	std::cin >> w;
	std::cout << std::endl;
	std::cout << "Input map height: ";
	std::cin >> h;
	std::cout << std::endl;
	std::cout << "Input number of monsters(to auto generate insert -1): ";
	std::cin >> m;
	std::cout << std::endl;

	
	bool loop = true;
	while (loop)
	{
		std::cout << "1) Difficulty EASY" << std::endl;
		std::cout << "2) Difficulty HARD" << std::endl;
		std::cout << "Input difficulty: ";
		std::cin >> d;
		std::cout << std::endl;
		switch (d)
		{
			case 1: diff = EASY; loop = false; break;
			case 2: diff = HARD; loop = false; break;

			default: std::cout << "Try again!" << std::endl;
		}
	}
	
	Server server(w,h,m,diff);
	server.unloadMap();
	Client client;
	client.loadMap();
	client.run();
	

	
}