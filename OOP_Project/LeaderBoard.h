#pragma once
#include"MemHelper.h"
#include"Constants.h"
#include<ctime>
#include<cstdio>
#include<fstream>
#include<SFML/Graphics.hpp>

inline void write2digits(int n, char* buf)
{
	buf[0] = (char)('0' + (n / 10) % 10);
	buf[1] = (char)('0' + (n % 10));

}

inline void write4digits(int n, char* buf)
{
	buf[0] = (char)('0' + (n / 1000) % 10);
	buf[1] = (char)('0' + (n / 100) % 10);
	buf[2] = (char)('0' + (n / 10) % 10);
	buf[3] = (char)('0' + (n) % 10);
}
inline void makeDate(int d, int m, int y, char* buf)
{
	write2digits(d, buf + 0);
	buf[2] = '/';
	write2digits(m, buf + 3);
	buf[5] = '/';
	write4digits(y, buf + 6);
	buf[10]='\0';
}
inline void copyStr(char* dest, const char* src)
{
	int i = 0;
    if (!dest || !src) return;
	while (src[i] != '\0')
	{
		dest[i] = src[i];
		i++;
	}
	dest[i] = '\0';
}

inline int getlen(const char* s)
{
	int i = 0;
	while (s[i])i++;
	return i;
}

inline int strcmp(const char* a, const char* b)
{
	while (*a && *b && *a == *b)
	{
		a++; b++;
	}
	return (unsigned char)(*a) - (unsigned char)(*b);
}

inline void concat(char* dest, const char* src,  unsigned int size) {
	if (!dest || !src)return;

	int pos = getlen(dest);
	int i = 0;
	while (src[i] != '\0' && pos < size - 1)
	{
		dest[pos++] = src[i++];
	}
	dest[pos] = '\0';
}

inline void zero(char* dest, int n)
{
	for (int i = 0; i < n; i++)
	{
		dest[i] = '\0';
	}
}


inline int strToInt(const char* s)
{
	if (!s)return 0;
	int res = 0;
	bool neg = false;
	int i = 0;
	if (s[0] == '-')
	{
		neg = true;
		i++;
	}
	while (s[i] >= '0' && s[i] <= '9')
	{
		res = res * 10 + s[i] - '0';
		i++;
	}
	return neg ? -res : res;
}

inline void intToStr(int n, char* buf,int bufCap)
{
	int i = 0;
	bool neg = n < 0;
	char temp[16];
	if (neg)n = -n;
 if (n == 0)
	{
		if (bufCap > 1)
		{
			buf[0] = '0';
			buf[1] = '\0';
		}
		else if (bufCap > 0)
		{
			buf[0] = '\0';
		}
		return;
	}
	while (n > 0 && i < 15)
	{
		temp[i++] = (char)('0' + n % 10);
		n /= 10;
	}
	if (neg && i < 15)temp[i++] = '-';

	int out = 0;
    for (int j = i - 1; j >= 0 && out < bufCap - 1; j--)
	{
		buf[out++]=temp[j];
	}
	buf[out] = '\0';
}

inline void formatScore(int n, char* buf, int bufCap)
{
	char raw[16];
	intToStr(n, raw, sizeof(raw));
	int rawlen = getlen(raw);
	int out = 0;
	for (int i = 0; i < rawlen && out < bufCap - 1; i++)
	{
		int remaining = rawlen - i;
		if (remaining % 3 == 0 && i != 0 && out < bufCap - 1)
		{
			
			buf[out++] = ',';

		}
		buf[out++] = raw[i];
	}
	buf[out] = '\0';
}

inline char* token(char* src, char delim, char** saveptr)
{
	char* start;

	if (src)
		*saveptr = src;
	if (!*saveptr || **saveptr == '\0')
		return nullptr;

	start = *saveptr;

	char* p = *saveptr;
	while (*p != '\0' && *p != delim) ++p;

	if (*p == delim)
	{
		*p = '\0';
		*saveptr = p + 1;
	}
	else
	{
		*saveptr = p;
	}

	return start;
}

inline void stripNewline(char* s)
{
	int n = getlen(s);
	while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r'))
		s[--n] = '\0';
}
class ScoreEntry
{
	const char* curDate;
	

	void stampDate()
	{
		std::time_t now = std::time(nullptr);
      std::tm t;
		localtime_s(&t, &now);
		makeDate(t.tm_mday, t.tm_mon + 1, t.tm_year + 1900, date);
	}
public:
	static const int NAME_CAP = 13;
	static const int MODE_CAP = 15;
	static const int DATE_CAP = 11;

	char playerName[NAME_CAP];;
	int totalScore;
	char gameMode[MODE_CAP];
	int level;
	char date[DATE_CAP];
	bool flawless;
	bool  valid;

	ScoreEntry() :totalScore(0), level(1), flawless(false), valid(false)
	{
		zero(playerName, NAME_CAP);
		zero(gameMode, MODE_CAP);
		zero(date, DATE_CAP);

	}
	//ScoreEntry(const char* name, int score, const char* mode, int lvl, bool wasFlawless = false):totalScore(score), level(lvl),flawless(wasFlawless)
	//{
	//	copyStr(playerName, name);
	//	copyStr(gameMode, mode);
	//}
	void init(const char* name, int score, const char* mode, int lvl, bool wasFlawless)
	{
		copyStr(playerName, name);
		copyStr(gameMode, mode);
		totalScore = score;
		level = lvl;
		flawless = wasFlawless;
		valid = true;
		stampDate();
	}

	void writeTo(std::ofstream&out)const
	{
        out << playerName << ',' << totalScore << ',' << gameMode << ',' << level << ',' << (flawless ? 1 : 0) << ',' << date << '\n';
	}
	bool readFrom(char* line)
	{
		stripNewline(line);
		if (line[0] == '#' || line[0] == '\0')return false;

		char* save = nullptr;
		char* tok;
		tok = token(line, ',', &save);
		if (!tok)return false;
		copyStr(playerName, tok);

		tok = token(nullptr, ',', &save);
		if (!tok)return false;
		totalScore = strToInt(tok);

		tok = token(nullptr, ',', &save);
		if (!tok)return false;
		level = strToInt(tok);

		tok = token(nullptr, ',', &save);
		if (!tok)return false;
		flawless = strToInt(tok);

		tok = token(nullptr, ',', &save);
		copyStr(date, tok ? tok : "??/??/????");

		valid = true;
		return true;
	}

	void getFormattedScore(char* buf, int bufCap)const
	{
		formatScore(totalScore, buf, bufCap);
	}
};

class ScoreEntryBuild
{
	char m_name[ScoreEntry::NAME_CAP];
	char m_mode[ScoreEntry::MODE_CAP];

	int  m_score;
	int  m_level;
	bool m_flawless;
public:
	ScoreEntryBuild(const char* name, const char* mode) :m_score(0), m_level(1), m_flawless(false)
	{
		copyStr(m_name, name);
		copyStr(m_mode, mode);
	}
	void reset()
	{
		m_score = 0;
		m_level = 1;
		m_flawless = false;
	}

	void rebelKill()
	{
		m_score += 50;
	}
	void shieldedKill()
	{
		m_score += 75;
	}
	void bazookakill()
	{
		m_score += 100;
	}
	void grenadeKill()
	{
		m_score += 100;
	}
	void paratrooperKill()
	{
		m_score += 150;
	}
	void mummyKill()
	{
		m_score += 100;
	}
	void  zombieKill()
	{
		m_score += 100;
	}
	void martianKill()
	{
		m_score += 200;
	}
	void normalBossKill()
	{
		m_score += 500;
	}
	void ultimateBossKill()
	{
		m_score += 1500;
	}
	void meleeKill()
	{
		m_score += 50;
	}
	void aerialKill()
	{
		m_score += 100;
	}
	void multiKill()
	{
		m_score += 200;
	}
	void massacreBonus(int count)
	{
		m_score += 300;
		if (count > 3)
		{
			m_score += (count - 3) * 50;
		}
	}
	void survivalClear()
	{
		m_score += 1000;
	}
	void campaignClear()
	{
		m_score += 3000;
	}
	void flawlessVictory()
	{
		m_score += 5000;
		m_flawless = true;
	}

	void setLevel(int l) { m_level = l; }
	int getCurrentScore()const { return m_score; }
	bool isFlawless()const { return m_flawless; }
	ScoreEntry build()const
	{
		ScoreEntry e;
		e.init(m_name, m_score, m_mode, m_level, m_flawless);
		return e;
	}
};


class Leaderboard
{
	char filePath[FILE_PATH_CAP];
	ScoreEntry entries[MAX_ENTRIES];
	int entryCount;

	int currentPage;
	int totalPages;

	bool nameEntryActive;
	char pendingName[ScoreEntry::NAME_CAP];
	int pendingNameLen;
	char pendingMode[ScoreEntry::MODE_CAP];
	int pendingScore;
	int pendingLevel;
	bool pendingFlawless;
	float cursorTimer;
	bool cursorVisible;

	unsigned int winH;
	unsigned int winW;

	sf::Font font;
	bool fontLoaded;

	sf::Text txtTitle;
	sf::Text txtSepLine;
	sf::Text txtHint;
	sf::Text txtEmpty;
	sf::Text txtHeaders[COL_COUNT];
	sf::Text txtPrev;
	sf::Text txtNext;
	sf::Text txtPageNum;

	sf::Text txtRows[ENTRIES_PER_PAGE][COL_COUNT];

	sf::Text txtNewRecord;
	sf::Text txtScorePreview;
	sf::Text txtNamePrompt;
	sf::Text txtNameInput;
	sf::Text txtNameHint;

	void swapE(ScoreEntry& a, ScoreEntry& b)
	{
		ScoreEntry t = a; a = b; b = t;
	}
	void sort()
	{
		for(int i=0;i<entryCount;i++)
			for(int j=0;j<entryCount-1-i;j++)
				if (entries[j].totalScore < entries[j + 1].totalScore)
					swapE(entries[j], entries[j + 1]);

	}

	void nextPage()
	{
		if (currentPage < totalPages - 1)
		{
			currentPage++;
			rebuildDisplay();
		}
	}
	
	void prevPage()
	{
     if (currentPage > 0)
		{
			currentPage--;
			rebuildDisplay();
		}
	}

	void getColPosition(float cols[COL_COUNT])const
	{
		float cx = (float)winW;
		cols[0] = cx - 450.f; //rank
		cols[1] = cx - 350.f;//name
		cols[2] = cx + 60;//score
		cols[3] = cx + 195;//mode
		cols[4] = cx + 315;//lvl
		cols[5] = cx + 400;//date
	}

	void configure(sf::Text& t, const char* str, unsigned int size, sf::Color col, float x, float y)
	{
		t.setFont(font);
		t.setString(str);
		t.setCharacterSize(size);
		t.setFillColor(col);
		t.setPosition(x, y);
	}

	void setupStaticText()
	{
		if (!fontLoaded)return;;

		const float cx = (float)(winW) / 2;
		const float tableY = 200;
		const float bot = (float)winH;

      configure(txtTitle, "HIGH SCORES", 54, title(), cx - 175, 28);
		configure(txtSepLine, "-------------------------------------------------------------", 16, sf::Color(70,70,70), cx - 450, tableY-24);
        configure(txtHint, "[LEFT/RIGHT] CHANGE PAGE         [ESC] BACK TO MENU", 18, dim(), cx - 295, bot-46);
		configure(txtEmpty, "NO SCORES YET. BE THE FIRST", 28, silver(), cx - 185,tableY+80);


		float cols[COL_COUNT];
		getColPosition(cols);
		const char* labels[COL_COUNT] = { "#","NAME","SCORE","MODE","LEVEL","DATE" };
		for (int i = 0; i < COL_COUNT; i++)
			configure(txtHeaders[i], labels[i], 22, header(), cols[i], tableY - 44);
		configure(txtPrev, "<< PREV", 22, header(), cx - 220, bot - 95);
		configure(txtNext, "Next >>", 22, header(), cx +80, bot - 95);
		configure(txtPageNum, "", 20, normal(), cx - 22, bot - 95);

		const float oy = (float)winH / 2.f;
		configure(txtNewRecord, "NEW HIGH SCORE!", 48, gold(), cx - 210, oy - 175);
		configure(txtScorePreview, "", 28, silver(), cx - 100, oy - 105);
		configure(txtNamePrompt, "Enter your name (12 characters): ", 26, normal(), cx - 235, oy - 52);
		configure(txtNameInput, "_", 38, gold(), cx - 130, oy);
		configure(txtNameHint, "[ENTER] Confirm          [BACKSPACE] Delete", 20, dim(), cx - 230, oy - 72);

	}

	void rebuildDisplay()
	{
		if (!fontLoaded)return;

		totalPages = entryCount == 0 ? 1 : (entryCount + ENTRIES_PER_PAGE - 1) / ENTRIES_PER_PAGE;
		if (currentPage >= totalPages)currentPage = totalPages - 1;
		if (currentPage < 0)currentPage = 0;
		char p1[8], p2[8], pgStr[20];

		intToStr(currentPage + 1, p1, sizeof(p1));
		intToStr(totalPages , p2, sizeof(p2));
		copyStr(pgStr, p1);
		concat(pgStr, "/",sizeof(pgStr));
		concat(pgStr, p2,sizeof(pgStr));
		txtPageNum.setString(pgStr);

		const int startIndx = currentPage * ENTRIES_PER_PAGE;
		for (int i = 0; i < ENTRIES_PER_PAGE; i++)
		{
			const int globalIndx = startIndx + i;
			if (globalIndx >= entryCount)
			{
				for (int j = 0; j < COL_COUNT; j++)
				{
					txtRows[i][j].setString("");
				}
				continue;
			}
			const ScoreEntry& e = entries[globalIndx];
			const int rk = globalIndx + 1;

			sf::Color rc = normal();
			if (rk == 1)rc = gold();
			else if (rk == 2)rc = silver();
			else if (rk == 3)rc = bronze();
			if (e.flawless)rc = flawless();

			for (int j = 0; j < COL_COUNT; j++)
			{
				txtRows[i][j].setFillColor(rc);
			}

			char rankBuf[8];
			intToStr(rk, rankBuf, sizeof(rankBuf));
			txtRows[i][0].setString(rankBuf);


			char nameBuf[ScoreEntry::NAME_CAP + 3];
			copyStr(nameBuf, e.playerName);
			if (e.flawless)
			{
				const int nl = getlen(nameBuf);
				if (nl < ScoreEntry::NAME_CAP - 2)
				{
					nameBuf[nl] = ' ';
					nameBuf[nl + 1] = '*';
					nameBuf[nl + 2] = '\0';
				}
			}
			txtRows[i][1].setString(nameBuf);

			char scoreBuf[16];
			e.getFormattedScore(scoreBuf, sizeof(scoreBuf));
			txtRows[i][2].setString(scoreBuf);

			txtRows[i][3].setString(e.gameMode);

			char lvlBuf[10];
			if (e.level == 4)
			{
				copyStr(lvlBuf, "BOSS");
			}
			else
			{
				char lvlNum[4];
				intToStr(e.level, lvlNum, sizeof(lvlBuf));
				copyStr(lvlBuf, "Lv ");
				concat(lvlBuf, lvlNum, sizeof(lvlBuf));
			}

			txtRows[i][4].setString(lvlBuf);

			txtRows[i][5].setString(e.date);
			 
		}

		



	}

	bool handleNameInput(const sf::Event& ev)
	{
		if (ev.type != sf::Event::TextEntered)return false;
		const unsigned int code = ev.text.unicode;
		if (code == 8)//backspace
		{
			if (pendingNameLen > 0)
			{
				pendingNameLen--;
				pendingName[pendingNameLen] = '\0';
			}
			return false;
		}

		if (code == 13)//enter
		{
			if (pendingNameLen == 0)
			{
				copyStr(pendingName, "UNKNOWN");
				pendingNameLen = getlen(pendingName);
			}

			ScoreEntry e;
			e.init(pendingName, pendingScore, pendingMode, pendingLevel, pendingFlawless);
			addEntry(e);
			return true;
		}

		if (code >= 32 && code < 127 && pendingNameLen < ScoreEntry::NAME_CAP - 1)
		{
			pendingName[pendingNameLen++] = (char)code;
			pendingName[pendingNameLen] = '\0';
		}
		return false;
	}

public:


   Leaderboard(const char* path = "leaderboard.csv") :entryCount(0), currentPage(0), totalPages(1), nameEntryActive(false), pendingNameLen(0), pendingScore(0), pendingLevel(1), pendingFlawless(false), cursorTimer(0.f), cursorVisible(true), winH(720), winW(1280), fontLoaded(false)
	{
		copyStr(filePath, path);
		zero(pendingName, ScoreEntry::NAME_CAP);
        zero(pendingMode, ScoreEntry::MODE_CAP);

		for (int i = 0; i < MAX_ENTRIES; i++)
		{
			entries[i] = ScoreEntry();
		}

	}
	~Leaderboard() {}
	bool loadFromFile()
	{
		std::ifstream in(filePath);
      if (!in.is_open())return false;
		entryCount = 0;
		char line[512];
		while (in.getline(line, sizeof(line)) && entryCount < MAX_ENTRIES)
		{
			ScoreEntry e;
			if (e.readFrom(line))
			{
				entries[entryCount++] = e;
			}
		}
		in.close();
		sort();
		rebuildDisplay();
		return true;
	}
	bool saveToFile()const
	{
		std::ofstream out(filePath);
		if (!out.is_open())return false;

		out << "# Metal Slug Leaderboard -- name, score, mode, level, flawless, date\n";

		for (int i = 0; i < entryCount; i++)
		{
			entries[i].writeTo(out);
		}
		out.close();
		return true;
	}
	void addEntry(const ScoreEntry& e)
	{
		if (entryCount < MAX_ENTRIES)
		{
			entries[entryCount++] = e;
		}
		else
		{
			if (e.totalScore <= entries[MAX_ENTRIES - 1].totalScore)
			{
				return;

			}
			entries[MAX_ENTRIES - 1] = e;
		}
		sort();
		saveToFile();
		rebuildDisplay();
	}

	void clear()
	{
		for (int i = 0; i < MAX_ENTRIES; i++)
			entries[i] = ScoreEntry();
		entryCount = 0;
		currentPage = 0;
		saveToFile();
		rebuildDisplay();
	}

	bool isEmpty()const { return entryCount == 0; }
	int getEntryCount()const { return entryCount; }
	int getHighScore()const
	{
		return entryCount > 0 ? entries[0].totalScore : 0;
	}
	int getRank(int s)const
	{
		for (int i = 0; i < entryCount; i++)
		{
			if (entries[i].totalScore == s)return i + 1;

		}
		return -1;
	}
	bool qualifies(int s)const
	{
		if (entryCount < MAX_ENTRIES) return true;
		return s > entries[MAX_ENTRIES - 1].totalScore;
	}
	const ScoreEntry* getEntity(int indx)const
	{
		if (indx < 0 || indx >= entryCount)return nullptr;
		return &entries[indx];
	}
	bool initGraphics(const char* fontP, unsigned int winW, unsigned int winH)
	{
		this->winW = winW;
		this->winH = winH;
		if (!font.loadFromFile(fontP))return false;
		fontLoaded = true;
		setupStaticText();
		rebuildDisplay();
		return true;
	}

	bool handleEvent(const sf::Event& ev)
	{
        if (nameEntryActive) return handleNameInput(ev);
		if (ev.type == sf::Event::KeyPressed)
		{
          if (ev.key.code == sf::Keyboard::Right)
				nextPage();
			else if (ev.key.code == sf::Keyboard::Left)
				prevPage();
			else if (ev.key.code == sf::Keyboard::Escape)
				return true;
			return false;
		}
		return false;
	}

	void update(float t)
	{
		if (!nameEntryActive)return;

		cursorTimer += t;
		if (cursorTimer >= 0.5f)
		{
			cursorTimer = 0.f;
			cursorVisible = !cursorVisible;
		}

	}

	void render(sf::RenderWindow& window)
	{
		if (!fontLoaded)return;
		window.draw(txtTitle);
		window.draw(txtSepLine);
		window.draw(txtHint);

		if (entryCount == 0)
		{
			window.draw(txtEmpty);
			return;
		}
		for (int i = 0; i < COL_COUNT; i++)
		{
			window.draw(txtHeaders[i]);
		}
		for (int i = 0; i < ENTRIES_PER_PAGE; i++)
			for (int j = 0; j < COL_COUNT; j++)
				window.draw(txtRows[i][j]);

		if (totalPages > 1)
		{
			if (currentPage > 0)window.draw(txtPrev);
			if (currentPage < totalPages - 1)window.draw(txtNext);
			window.draw(txtPageNum);
		}
	}

	void renderNameEntry(sf::RenderWindow& window)
	{
		if (!fontLoaded || !nameEntryActive)return;

		window.draw(txtNewRecord);
		window.draw(txtScorePreview);
		window.draw(txtNamePrompt);
		window.draw(txtNameHint);

		char disp[ScoreEntry::NAME_CAP + 2];
		copyStr(disp, pendingName);
		int dLen = getlen(disp);
		disp[dLen] = cursorVisible ? '_' : ' ';;
		disp[dLen + 1] = '\0';
		txtNameInput.setString(disp);

		window.draw(txtNameInput);
	}

	void beginNameEntry(int runScore, const char* mode, int lvl, bool flawless)
	{
		pendingScore = runScore;
		pendingLevel = lvl;
		pendingFlawless = flawless;
		pendingNameLen = 0;
		zero(pendingName, ScoreEntry::NAME_CAP);
		copyStr(pendingMode, mode);

		nameEntryActive = true;
		cursorTimer = 0.f;
		cursorVisible = true;


		char scoreBuf[16];
		formatScore(runScore, scoreBuf, sizeof(scoreBuf));
		char preview[32];
		copyStr(preview,  "Score: ");
		concat(preview, scoreBuf, sizeof(preview));
		txtScorePreview.setString(preview);
	}

	bool isNameEntryActive()const { return nameEntryActive; }

	static  sf::Color gold() { return GOLD; }
	static  sf::Color silver() { return SILVER; }
	static  sf::Color bronze() { return BRONZE; }
	static  sf::Color normal() { return COL_NORMAL; }
	static  sf::Color header() { return HEADER; }
	static  sf::Color title() { return BG_TITLE; }
	static  sf::Color flawless() { return FLAWLESS; }
	static  sf::Color dim() { return sf::Color(140,140,140); }




};