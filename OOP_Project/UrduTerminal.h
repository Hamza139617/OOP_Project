#pragma once

#include"Constants.h"
#include<SFML/Graphics.hpp>
#include"Soldier.h"

class KeyComboDetector
{
public:
	long pressTimes[COMBO_MAX_PRESSES];
	int pressCount;
	int targetKey;
	long windowMs;
	int reqCount;
public:
	KeyComboDetector() :targetKey(-1), windowMs(2000), reqCount(3), pressCount(0)
	{
		for (int i = 0; i < COMBO_MAX_PRESSES; i++)
		{
			pressTimes[i] = 0;
		}
	}

	bool onKeyPress(int key, long curTimeMs)
	{
		if (key != targetKey)return false;

		if (pressCount < COMBO_MAX_PRESSES)pressTimes[pressCount++] = curTimeMs;
		else
		{
			for (int i = 0; i < COMBO_MAX_PRESSES-1; i++)
			{
				pressTimes[i] = pressTimes[i + 1];
			}
			pressTimes[COMBO_MAX_PRESSES - 1] = curTimeMs;
		}
		int cutoff = curTimeMs - windowMs;
		int newCount = 0;
		for (int i = 0; i < pressCount; i++)
		{
			if (pressTimes[i] >= cutoff)
				pressTimes[newCount++] = pressTimes[i];
		}
		pressCount = newCount;
		if (pressCount >= reqCount)
		{
			pressCount = 0;
			return true;
		}
		return false;
	}
	void reset()
	{
		pressCount = 0;
		for (int i = 0; i < COMBO_MAX_PRESSES; i++)
		{
			pressTimes[i] = 0;;
		}
	}
};

class CommandHistory
{
	void copyStr(char* dest, const char* src, int n)
	{
		int i = 0;
		while (i < n-1 && src[i] != '\0')
		{
			dest[i++] = src[i++];
		}
		dest[i] = '\0';
	}
	char entries[HISTORY_MAX][HISTORY_ENTRY_LEN];
	int count;
	int maxEntries;
	int navIndx;

public:
	CommandHistory() :count(0), maxEntries(HISTORY_MAX), navIndx(-1)
	{
		for (int i = 0; i < HISTORY_MAX; i++)
		{
			entries[i][0] = '\0';
		}
	}
	void push(const char* cmd)
	{
		if (!cmd || cmd[0] == '\0')
			return;
		for (int i = HISTORY_MAX - 1; i > 0; i--)
		{
			copyStr(entries[i], entries[i - 1], HISTORY_ENTRY_LEN);
		}
		copyStr(entries[0], cmd, HISTORY_ENTRY_LEN);
		if (count < maxEntries)count++;
		navIndx = -1;
	}
	const char* navigateUp()
	{
		if (count == 0)return nullptr;
		navIndx++;
		if (navIndx >= count)navIndx = count - 1;
		return entries[navIndx];
	}
	const char* navigateDown()
	{
		if (navIndx <= 0) 
		{
			navIndx = -1;
			return nullptr;
		}
		navIndx--;
		return navIndx >= 0 ? entries[navIndx] : nullptr;
	}
	void resetNav()
	{
		navIndx = -1;
	}
	void clear()
	{
		count = 0;
		navIndx = -1;
		for (int i = 0; i < HISTORY_MAX; i++)
		{
			entries[i][0] = 0;
		}
	}
};

class Token
{
public:
	int type;
	int pos;
	char value[32];
public:
	Token() :type(UNKNOWN), pos(0), value{ 0 } {}

};

class TokenList
{
public:
	Token tokens[32];
	int count;
	int capacity;
public:
	TokenList() :count(0), capacity(32) {}
	void addToken(const Token& t)
	{
		if (count < capacity)tokens[count++] = t;
	}
	bool isFull()const { return count >= capacity; }
	void reset() { count = 0; }
};

class GameRunTime
{
	void toStr(int val, char* buf, int bufSize)const
	{
		if (bufSize <= 0)return;
		if (val == 0)
		{
			buf[0] = '0'; 
			buf[1] = '\0';
			return;
		}
		bool neg = (val < 0);
		unsigned int uval = neg ? (unsigned int)(-(val + 1)) + 1 : (unsigned int)val;
		char temp[16];
		int i = 0;
		while (uval > 0 && i < 15)
		{
			temp[i++] = '0' + (uval % 10);
			uval /= 10;
		}
		if (neg && i < 15)
		{
			temp[i++] = '-';

		}
		int out = 0;
		for (int j = i - 1; j >= 0 && out < bufSize - 1; j--)
		{
			buf[out++] = temp[j];
		}
		buf[out] = '\0';

	}

	void appendStr(char* dest, int destS, const char* src)const
	{
		if (!src)return;
		int len = 0;
		while (dest[len])
		{
			len++;
		}
		int i = 0;
		while (src[i] && len < destS - 1)
		{
			dest[len++] = src[i++];
		}
		dest[len] = '\0';
	}

	void appendInt(char* dest, int destS, int val)const
	{
		char temp[16];
		toStr(val, temp, 16);
		appendStr(dest, destS,temp);
	}

	void buildError(const char* field)
	{
		output[0] = '\0';
		appendStr(output, MAX_OUTPUT, "ERROR: Unknown field: ");
		appendStr(output, MAX_OUTPUT, field);
	}

	void buildOkChange(const char* field, const char* op, int val, int result)
	{
		output[0] = '\0';
		appendStr(output, MAX_OUTPUT, "OK: ");
		appendStr(output, MAX_OUTPUT, field);
		appendStr(output, MAX_OUTPUT, " ");
		appendStr(output, MAX_OUTPUT, op);
		appendStr(output, MAX_OUTPUT,  " ");
		appendInt(output, MAX_OUTPUT, val);
		appendStr(output, MAX_OUTPUT,  " -> ");
		appendInt(output, MAX_OUTPUT, result);
		// output: OK: [field] += [val] -> [result]
	}

	void buildOkSet(const char* field, int val)
	{
		output[0] = '\0';
		appendStr(output, MAX_OUTPUT, "OK: ");
		appendStr(output, MAX_OUTPUT, field);
		appendStr(output, MAX_OUTPUT, " = ");
		appendInt(output, MAX_OUTPUT, val);
		//output: OK: [field] = [val]
	}

	void buildOkRead(const char* field, int val)
	{
		output[0] = '\0';
		appendStr(output, MAX_OUTPUT, field);
		appendStr(output, MAX_OUTPUT, " = ");
		appendInt(output, MAX_OUTPUT, val);
		//output: [field] = [val]
	}
public:

	char fieldNames[MAX_FIELDS][32];
	int* fieldPtrs[MAX_FIELDS];
	int fieldCount;
	char output[MAX_OUTPUT];
	GameRunTime() :fieldCount(0), output{ '\0' }
	{
		for (int i = 0; i < MAX_FIELDS; i++)
		{
			fieldNames[i][0] = '\0';
			fieldPtrs[i] = nullptr;
		}
	}

	void clearFields()
	{
		fieldCount = 0;
		for (int i = 0; i < MAX_FIELDS; i++)
		{
			fieldNames[i][0] = '\0';
			fieldPtrs[i] = nullptr;
		}
	}

	bool regField(const char* name, int* ptr)
	{
		if (fieldCount >= MAX_FIELDS)return false;
		if (!name || !ptr)return false;
		int i = 0;
		while (name[i] && i < 31)
		{
			char c = name[i];
			fieldNames[fieldCount][i] = (c >= 'a' && c <= 'z') ? c - 32 : c;
			i++;
		}
		fieldNames[fieldCount][i] = '\0';
		fieldPtrs[fieldCount] = ptr;
		fieldCount++;
		return true;
	}

	int findIndx(const char* name)const
	{
		if (!name)return-1;
		for (int i = 0; i < fieldCount; i++)
		{
			const char* a = fieldNames[i];
			const char* b = name;
			bool match = true;
			int j = 0;
			while (a[j] || b[j])
			{
				char ca = a[j];
				char cb = b[j];
				if (ca >= 'a' && ca <= 'z')ca -= 32;
				if (cb >= 'a' && cb <= 'z')cb -= 32;
				if (ca != cb)
				{
					match = false;
					break;
				}
				j++;
			}
			if (match) return i;
		}
		return -1;
	}

	bool isValidField(const char* field)const
	{
		return findIndx(field) != -1;
	}

	bool modifyField(const char* field, int x)
	{
		int indx = findIndx(field);
		if (indx == -1)
		{
			buildError(field);
			return false;
		}
		*fieldPtrs[indx] += x;
		buildOkChange(field, "+=", x, *fieldPtrs[indx]);
		return true;
	}

	bool subtractField(const char* field, int x)
	{

		int indx = findIndx(field);
		if (indx == -1)
		{
			buildError(field);
			return false;
		}
		*fieldPtrs[indx] -= x;
		buildOkChange(field, "-=", x, *fieldPtrs[indx]);
		return true;
	}

	bool setField(const char* field, int x)
	{
		int indx = findIndx(field);
		if (indx == -1)
		{
			buildError(field);
			return false;
		}
		*fieldPtrs[indx] = x;
		buildOkSet(field, x);
		return true;
	}

	bool printField(const char* field)
	{
		int indx = findIndx(field);
		if (indx == -1)
		{
			buildError(field);
			return false;
		}
		buildOkRead(field, *fieldPtrs[indx]);
		return true;
	}

	void clearOutput()
	{
		output[0] = '\0';
	}


};

class Tokenizer
{
	void skipWhiteSpace()
	{
		while (input[position] == ' ' || input[position] == '\t' || input[position] == '\r')
			position++;

	}
	void readWord(char* word)
	{
		int i = 0;
		while (isAlphabet(input[position]) && i < 31)
		{
			char c = input[position++];
			word[i++] = (c >= 'a' && c <= 'z') ? c - 32 : c;
		}
		word[i] = '\0';
	}

	void readNumber(char* word)
	{
		int i = 0;
		if (input[position] == '-')
		{
			word[i++] = input[position++];

		}
		while (isDigit(input[position]) && i < 31)
			word[i++] = input[position++];
		word[i] = '\0';
	}

	bool isAlphabet(char c)const
	{
		return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
	}

	bool isDigit(char c)const
	{
		return c >= '0' && c <= '9';
	}

	bool areEq(const char* a, const char* b)const
	{
		if (!a || !b)return false;
		int i = 0;
		while (a[i] && b[i])
		{
			char ca = a[i];
			char cb = b[i];
			if (ca >= 'a' && ca <= 'z')ca -= 32;
			if (cb >= 'a' && cb <= 'z')cb -= 32;
			if (ca != cb)return false;
			i++;
		}
		return a[i] == '\0' && b[i] == '\0';
	}

	void copyStr(char* dest, const  char* src, int len)const
	{
		int i = 0;
		while (src[i] && i < len - 1)
		{
			dest[i] = src[i];
			i++;
		}
		dest[i] = '\0';
	}
public:
	const char* input;
	int position;
	TokenList output;
	Tokenizer() :input(nullptr), position(0) {}
	void setInput(const char* line)
	{
		input = line;
		position = 0;
		output.reset();
	}

	void  tokenize()
	{
		if (!input)return;
		skipWhiteSpace();
		while (input[position] != '\0' && !output.isFull())
		{
			char c = input[position];
			if (c == ',')
			{
				Token t;
				t.type = TOKEN_COMMA;
				t.pos = position;
				t.value[0] = ',';
				t.value[1] = '\0';
				output.addToken(t);
				position++;
				skipWhiteSpace();
				continue;

			}
			if (isDigit(c) || (c == '-' && isDigit(input[position + 1])))
			{
				Token t;
				t.pos = position;
				readNumber(t.value);
				t.type = TOKEN_NUMBER;
				output.addToken(t);
				skipWhiteSpace();
				continue;
			}
			if (isAlphabet(c))
			{
				char word[32];
				int startPos = position;
				readWord(word);
				Token t;
				t.pos = startPos;
				if (isKeyword(word))
				{
					t.type = TOKEN_KEYWORD;
					copyStr(t.value, word, 32);
				}
				else if (isValidField(word))
				{
					t.type = TOKEN_FIELD;
					copyStr(t.value, word, 32);
				}
				else
				{
					t.type = TOKEN_UNKNOWN;
					copyStr(t.value, word, 32);
				}
				output.addToken(t);
				skipWhiteSpace();
				continue;
			}
			position++;
		}
		Token end;
		end.type = TOKEN_END;
		end.pos = position;
		end.value[0] = '\0';
		output.addToken(end);
	}

	bool isKeyword(const char* word)const
	{
		return areEq(word, "JAMA") || areEq(word, "NIKALO") || areEq(word, "RAKH") || areEq(word, "DIKHA");
	}

	bool isValidField(const char* word)const
	{
		return areEq(word, "LIVES") || areEq(word, "AMMO") || areEq(word, "GRENADES") || areEq(word, "HEALTH") || areEq(word, "SCORE");
	}


};














class Instruction
{
public:
	int opcode;
	char target[32];
	int operand;

public:
	Instruction() :opcode(UNKNOWN), operand(0)
	{
		target[0] = '\0';
	}
	virtual ~Instruction() {}
	virtual void execute(GameRunTime* runtime) = 0;
};


class AddInstruction :public Instruction
{
public:
	AddInstruction()
	{
		opcode = ADD;
	}
	void execute(GameRunTime* runtime)
	{
		if (runtime)runtime->modifyField(target, operand);
	}
};

class SubtractInstruction :public Instruction
{
public:
	SubtractInstruction()
	{
		opcode = SUBTRACT;
	}
	void execute(GameRunTime* runtime)
	{
		if (runtime)runtime->subtractField(target, operand);
	}
};

class SetInstruction :public Instruction
{
public:
	SetInstruction()
	{
		opcode = SET;
	}
	void execute(GameRunTime* runtime)
	{
		if (runtime)runtime->setField(target, operand);
	}
};

class PrintInstruction :public Instruction
{
public:
	PrintInstruction()
	{
		opcode = PRINT;
	}
	void execute(GameRunTime* runtime)
	{
		if (runtime)runtime->printField(target);
	}
};

class Parser
{
	Instruction* parseAdd()
	{
		if (!parseFieldComma(add.target, add.operand))return nullptr;
		return &add;
	}
	Instruction* parseSubtract()
	{
		if(!parseFieldComma(subtract.target, subtract.operand))return nullptr;
		return &subtract;
	}
	Instruction* parseSet()
	{
		if (!parseFieldComma(set.target, set.operand))return nullptr;
		return &set;
	}

	Instruction* parsePrint()
	{
		Token* field = see();
		if (!field || field->type != TOKEN_FIELD)
		{
			setError("DIKHA requires a valid field name");
			return nullptr;

		}
		consume();
		copyStr(print.target, field->value, 32);
		return &print;
	}

	bool parseFieldComma(char* field, int& val)
	{
		Token* t = see();
		if (!t || t->type != TOKEN_FIELD)
		{
			setError("Expected field  name (LIVES/AMMO/GRENADES/HEALTH/SCORE)");
			return false;

		}
		consume();
		copyStr(field, t->value, 32);

		Token* comma = see();

		if (!comma || comma->type != TOKEN_COMMA)
		{
			setError("Expected comma after field name");
			return false;
		}
		consume();


		Token* num = see();
		if (!num || num->type != TOKEN_NUMBER)
		{
			setError("Expected integer after comma");
			return false;
		}
		consume();

		val = strToInt(num->value);
		return true;
	}

	Token* see()
	{
		if (!list || curIndx >= list->count)return nullptr;
		return &list->tokens[curIndx];
	}

	Token* consume()

	{
		if (!list || curIndx >= list->count)return nullptr;
		return &list->tokens[curIndx++];
	}

	bool expect(int type)
	{
		Token* t = see();
		return t && t->type == type;
	}

	void setError(const char* error)
	{
	this->error = true;
		int i = 0;
		while (error[i] && i < 127)
		{
			lastError[i] = error[i];
			i++;
		}
		lastError[i] = '\0';
	}

	int strToInt(const char* s)const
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

	bool areEq(const char* a, const char* b)const
	{
		if (!a || !b)return false;
		int i = 0;
		while (a[i] && b[i])
		{
			char ca = a[i];
			char cb = b[i];
			if (ca >= 'a' && ca <= 'z')ca -= 32;
			if (cb >= 'a' && cb <= 'z')cb -= 32;
			if (ca != cb)return false;
			i++;
		}
		return a[i] == '\0' && b[i] == '\0';
	}

	void copyStr(char* dest, const  char* src, int len)const
	{
		int i = 0;
		while (src[i] && i < len - 1)
		{
			dest[i] = src[i];
			i++;
		}
		dest[i] = '\0';
	}
public:
	TokenList* list;
	int curIndx;
	char lastError[128];
	bool error;

	AddInstruction add;
	SubtractInstruction subtract;
	SetInstruction set;
	PrintInstruction print;

	Parser() :list(nullptr), curIndx(0), error(false), lastError{ '\0' } {}
	
	void setTokenList(TokenList* t)
	{
		list = t;
		curIndx = 0;
		error = false;
		lastError[0] = '\0';
	}

	bool hasError()const { return error; }

	Instruction* parse()
	{
		if (!list || list->count == 0)
		{
			setError("Empty error");
			return nullptr;
		}
		Token* t = see();
		if (!t || t->type != TOKEN_KEYWORD)
		{
			setError("Expected keyword (JAMA/NIKALO/RAKH/DIKHA)");
			return nullptr;
		}
		consume();

		if (areEq(t->value, "JAMA"))return parseAdd();
		if (areEq(t->value, "NIKALO"))return parseSubtract();
		if (areEq(t->value, "RAKH"))return parseSet();
		if (areEq(t->value, "DIKHA"))return parsePrint();

		setError("Unknown keyword");
		return nullptr;
	}
};

class Interpreter
{
	void setError(const char* error)
	{
		this->error = true;
		copyStr(lastError, error, 128);
		if (runtime)copyStr(runtime->output, error, MAX_OUTPUT);
	}

	void copyStr(char* dest, const char* src, int len)const
	{
		if (!dest || !src)return;
		int i = 0;
		while (src[i] && i < len - 1)
		{
			dest[i] = src[i];
			i++;

		}
		dest[i] = '\0';
	}

	void  appendStr(char* dest, int maxlen, const char* src)const
	{
		if (!src)return;
		int len = 0;
		while (dest[len])len++;
		int i = 0;
		while (src[i] && i < maxlen - 1)
		{
			dest[len++] = src[i++];
		}
		dest[len] = '\0';
	}
public:
	Tokenizer tokenizer;
	Parser parser;
	GameRunTime* runtime;
	char lastError[128];
	bool error;
	Interpreter() :runtime(nullptr), error(false)
	{
		lastError[0] = '\0';
	}

	void setRuntime(GameRunTime* r) { runtime = r; }

	bool run(const char* input)
	{
		error = false;
		lastError[0] = '\0';
		if (!input || input[0] == '\0')
		{
			setError("Empty command");
			return false;

		}
		tokenizer.setInput(input);
		tokenizer.tokenize();


		parser.setTokenList(&tokenizer.output);
		Instruction* ins = parser.parse();

		if (parser.hasError() || !ins)
		{
			copyStr(lastError, parser.lastError, 128);
			error = true;

			if (runtime)
			{
				char msg[256];
				msg[0] = '\0';
				appendStr(msg, 256, "ERROR: ");
				appendStr(msg, 256, parser.lastError);
				copyStr(runtime->output, msg, MAX_OUTPUT);
			}
			return false;
		}

		ins->execute(runtime);
		return true;
	}
	
	bool hasError()const { return error; }
	void clearError()
	{
		error = false;
		lastError[0] = '\0';
	}


};

class PollingInput
{
public:
	static const int TRACKED = 46;
	sf::Keyboard::Key keys[TRACKED];
	bool wasDown[TRACKED];
	bool isDown[TRACKED];
	int count;
	PollingInput() :count(0)
	{
		for (int i = 0; i < TRACKED; i++)
		{
			keys[i] = sf::Keyboard::Unknown;
			wasDown[i] = false;
			isDown[i] = false;
		}
		register_(sf::Keyboard::D);
		register_(sf::Keyboard::BackSpace);
		register_(sf::Keyboard::Return);
		register_(sf::Keyboard::Up);
		register_(sf::Keyboard::Down);
		register_(sf::Keyboard::Escape);

		register_(sf::Keyboard::A);
		register_(sf::Keyboard::B);
		register_(sf::Keyboard::C);
		register_(sf::Keyboard::E);
		register_(sf::Keyboard::F);
		register_(sf::Keyboard::G);
		register_(sf::Keyboard::H);
		register_(sf::Keyboard::I);
		register_(sf::Keyboard::J);
		register_(sf::Keyboard::K);
		register_(sf::Keyboard::L);
		register_(sf::Keyboard::M);
		register_(sf::Keyboard::N);
		register_(sf::Keyboard::O);
		register_(sf::Keyboard::P);
		register_(sf::Keyboard::Q);
		register_(sf::Keyboard::R);
		register_(sf::Keyboard::S);
		register_(sf::Keyboard::T);
		register_(sf::Keyboard::U);
		register_(sf::Keyboard::V);
		register_(sf::Keyboard::W);
		register_(sf::Keyboard::X);
		register_(sf::Keyboard::Y);
		register_(sf::Keyboard::Z);

		register_(sf::Keyboard::Num0);
		register_(sf::Keyboard::Num1);
		register_(sf::Keyboard::Num2);
		register_(sf::Keyboard::Num3);
		register_(sf::Keyboard::Num4);
		register_(sf::Keyboard::Num5);
		register_(sf::Keyboard::Num6);
		register_(sf::Keyboard::Num7);
		register_(sf::Keyboard::Num8);
		register_(sf::Keyboard::Num9);

		register_(sf::Keyboard::Comma);
		register_(sf::Keyboard::Space);

	}

	void register_(sf::Keyboard::Key k)
	{
		if (count >= TRACKED)return;
		keys[count++] = k;
	}
	void poll()
	{
		for (int i = 0; i < count; i++)
		{
			wasDown[i] = isDown[i];
			isDown[i] = sf::Keyboard::isKeyPressed(keys[i]);
		}
	}

	bool justPressed(sf::Keyboard::Key k)const
	{
		for (int i = 0; i < count; i++)
		{
			if (keys[i] == k)
			{
				return isDown[i] && !wasDown[i];
			}
		}
		return false;
	}

	bool held(sf::Keyboard::Key k)const
	{
		return sf::Keyboard::isKeyPressed(k);
	}

	char toChar(sf::Keyboard::Key k, bool shift = false)const
	{
		if (k >= sf::Keyboard::A && k <= sf::Keyboard::Z)
		{
			return (char)('A' + (k - sf::Keyboard::A));
		}

		if (k >= sf::Keyboard::Num0 && k <= sf::Keyboard::Num9)
		{
			return (char)('0' + (k - sf::Keyboard::Num0));
		}

		if (k == sf::Keyboard::Comma)return',';
		if (k == sf::Keyboard::Space)return' ';
		if (k == sf::Keyboard::Hyphen)return '-';
		return '\0';
	}

};
class UrduTerminal
{
	char inputBuf[INPUT_MAX];
	int inputLen;

	PollingInput polling;

	char outputLines[OUTPUT_LINES][LINE_BUF_LEN];
	int nextOutput;
	int outputCount;

	sf::Texture sharedPixelTex;
	bool texLoaded;

	sf::Sprite panelSp;;
	sf::Sprite inputBoxSp;

	sf::Text outputText[OUTPUT_LINES];
	sf::Text inputText;
	sf::Text cursorText;
	sf::Text headerText;
	sf::Font* font;

	float panelY;
	float panelH;
	float inputLineY;
	float inputBoxY;


	float cursorBlinkTimer;
	bool cursorVisible;

 inline static constexpr const char PROMPT[] = ">> ";

	unsigned int winW, winH;

	void onCharInput(char c)
	{
		if (inputLen >= INPUT_MAX - 1)return;
		inputBuf[inputLen++] = c;
		inputBuf[inputLen] = '\0';
	}

	void onBackSpace()
	{
		if (inputLen > 0)
		{
			inputLen--;
			inputBuf[inputLen] = '\0';
		}
	}

	void setInput(const char* text)
	{
		inputLen = 0;
		inputBuf[0] = '\0';
		if (!text)return;
		int i = 0;
		while (text[i] && inputLen < INPUT_MAX - 1)
		{
			inputBuf[inputLen++] = text[i++];

		}

		inputBuf[inputLen] = '\0';
	}

	void submitCommand()
	{
		if (inputLen == 0)
			return;

		char echo[INPUT_MAX + 8];
		echo[0] = '\0';
		appendStr(echo, sizeof(echo), PROMPT);
		appendStr(echo, sizeof(echo), inputBuf);

		appendToDisplay(echo);

		history.push(inputBuf);
		interpreter.run(inputBuf);

		if (interpreter.runtime && interpreter.runtime->output[0] != '\0')
		{
			appendToDisplay(interpreter.runtime->output);
			interpreter.runtime->clearOutput();
		}
		clearInput();
	}

	void appendStr(char* dest, int maxLen, const char* src)const
	{
		if (!src)return;
		int len = 0;
		while (dest[len])len++;
		int i = 0;
		while (src[i] && len < maxLen - 1)
		{
			dest[len++] = src[i++];
		}
		dest[len] = '\0';
	}

	void copyStr(char* dest, const char* src, int maxLen)const
	{
		if (!dest || !src)return;
		int i = 0;
		while (src[i] && i < maxLen - 1) {
			dest[i] = src[i];
			i++;
		}
		dest[i] = '\0';
	}
public:
	bool isActive;
	Interpreter interpreter;
	CommandHistory history;
	KeyComboDetector comboDetector;
	UrduTerminal() :isActive(false), inputLen(0), nextOutput(0), outputCount(0), font(nullptr),panelY(0.f),panelH(0.f),inputLineY(0.f),inputBoxY(0.f), cursorBlinkTimer(0.0f), cursorVisible(true), winW(800), winH(600)
	{
		inputBuf[0] = '\0';
		for (int i = 0; i < OUTPUT_LINES; i++)
		{
			outputLines[i][0] = '\0';
		}
		comboDetector.targetKey = sf::Keyboard::D;
		comboDetector.windowMs = 2000;
		comboDetector.reqCount = 3;


	}

	bool init(sf::Font& f, unsigned int windowW, unsigned int windowH, GameRunTime* runtime)
	{
		
		
		
		
		
		
		font = &f;
		winW = windowW;
		winH = windowH;

		panelY = 0.f;
		panelH = 220.f;
		inputBoxY = panelH - 28.f;
		inputLineY = panelH - 26.f;

		interpreter.setRuntime(runtime);

		if (sharedPixelTex.loadFromFile("Sprites/white1x1.png"))
		{
			texLoaded = true;

			panelSp.setTexture(sharedPixelTex);
			panelSp.setColor(sf::Color(10, 10, 20, 220));
			panelSp.setPosition(0.f, panelY);
			panelSp.setScale((float)winW, panelH);

			inputBoxSp.setTexture(sharedPixelTex);
			inputBoxSp.setColor(sf::Color(30, 30, 30, 200));
			inputBoxSp.setPosition(2.f, inputBoxY);
			inputBoxSp.setScale((float)winH - 4.f, 26.f);
		}

		//panelSp.setTexture(sharedPixelTex);
		//panelSp.setColor(sf::Color(10, 10, 20, 220));
		//panelSp.setPosition(0.f, panelY);
		//panelSp.setScale((float)winH, panelH);

		//inputBoxSp.setTexture(sharedPixelTex);
		//inputBoxSp.setColor(sf::Color(0, 0, 0, 200));
		//inputBoxSp.setPosition(2.f, inputBoxY);
		//inputBoxSp.setScale((float)winH-4.f, 24.f);

		headerText.setFont(f);
		headerText.setCharacterSize(14);
		headerText.setFillColor(sf::Color(0, 255, 100));
		headerText.setPosition(8, panelY + 4);
		headerText.setString("[ URDU ASSEMBLY TERMINAL ]  (ESC to close)");

		const float LINE_H = 18.f;
		const float startY = panelY + 24.f;

		for (int i = 0; i < OUTPUT_LINES; i++)
		{
			outputText[i].setFont(f);
			outputText[i].setCharacterSize(14);
			outputText[i].setFillColor(sf::Color(200, 220, 200));
			outputText[i].setPosition(8.f, startY + i * LINE_H);

		}

		inputText.setFont(f);
		inputText.setCharacterSize(14);
		inputText.setFillColor(sf::Color(255, 255, 255));
		inputText.setPosition(8.f, inputLineY);

		cursorText.setFont(f);
		cursorText.setCharacterSize(14);
		cursorText.setFillColor(sf::Color(0, 255, 0100));
		cursorText.setString("|");
		cursorText.setPosition(8.f + PROMPT_LEN * CHAR_W, inputLineY);

		return texLoaded;
	}

	void updateInput(float t, long currentMs)
	{
		polling.poll();
		if (!isActive && polling.justPressed(sf::Keyboard::D))
		{
			if (comboDetector.onKeyPress(sf::Keyboard::D, currentMs))
				toggle();
		}
		if (!isActive)return;

		if (polling.justPressed(sf::Keyboard::Escape))
		{
			close();
			return;

		}

		if (polling.justPressed(sf::Keyboard::Return))
		{
			submitCommand();
			return;

		}

		if (polling.justPressed(sf::Keyboard::Backspace))
		{
			onBackSpace();
			return;
		}

		if (polling.justPressed(sf::Keyboard::Up))
		{
			const char* prev = history.navigateUp();
			if (prev)setInput(prev);
			return;
		}

		if (polling.justPressed(sf::Keyboard::Down))
		{
			const char* next = history.navigateDown();
			setInput(next ? next : "");
			return;
		}

		const sf::Keyboard::Key printable[] = {
			(sf::Keyboard::A),
		(sf::Keyboard::B),
		(sf::Keyboard::C),
		(sf::Keyboard::D),
		(sf::Keyboard::E),
		(sf::Keyboard::F),
		(sf::Keyboard::G),
		(sf::Keyboard::H),
		(sf::Keyboard::I),
		(sf::Keyboard::J),
		(sf::Keyboard::K),
		(sf::Keyboard::L),
		(sf::Keyboard::M),
		(sf::Keyboard::N),
		(sf::Keyboard::O),
		(sf::Keyboard::P),
		(sf::Keyboard::Q),
		(sf::Keyboard::R),
		(sf::Keyboard::S),
		(sf::Keyboard::T),
		(sf::Keyboard::U),
		(sf::Keyboard::V),
		(sf::Keyboard::W),
		(sf::Keyboard::X),
		(sf::Keyboard::Y),
		(sf::Keyboard::Z),
		(sf::Keyboard::Num0),
		(sf::Keyboard::Num9),
		(sf::Keyboard::Num8),
		(sf::Keyboard::Num7),
		(sf::Keyboard::Num6),
		(sf::Keyboard::Num5),
		(sf::Keyboard::Num4),
		(sf::Keyboard::Num3),
		(sf::Keyboard::Num2),
		(sf::Keyboard::Num1),
		(sf::Keyboard::Comma),
		(sf::Keyboard::Space),
		(sf::Keyboard::Hyphen)
		};
		const int PRINTABLE_COUNT = 39;
		for (int i = 0; i < PRINTABLE_COUNT; i++)
		{
			if (polling.justPressed(printable[i]))
			{
				char c = polling.toChar(printable[i]);
				if (c != '\0')  onCharInput(c);
			}
		}
	}

	//bool onSFMLEvent(const sf::Event& event, long currentMs)
	//{
	//	if (event.type == sf::Event::KeyPressed)
	//	{
	//		if (comboDetector.onKeyPress(event.key.code,currentMs))
	//		{
	//			toggle();
	//			return true;
	//		}
	//	}
	//	if (!isActive)return false;

	//	if (event.type == sf::Event::KeyPressed)
	//	{
	//		if (event.key.code == sf::Keyboard::Escape)
	//		{
	//			close();
	//			return true;
	//		}
	//		if (event.key.code == sf::Keyboard::BackSpace)
	//		{

	//			onBackSpace();
	//			return true;
	//		}
	//		if (event.key.code == sf::Keyboard::Up)
	//		{
	//			const char* prev = history.navigateUp();
	//			if (prev)setInput(prev);
	//			return true;
	//		}
	//		if (event.key.code == sf::Keyboard::Down)
	//		{
	//			const char* next = history.navigateDown();
	//			setInput(next ? next : "");
	//			return true;
	//		}
	//		return true;

	//	}
	//	if (event.type == sf::Event::TextEntered)
	//	{
	//		unsigned int u = event.text.unicode;
	//		if (u >= 32 && u < 127)
	//		{
	//			onCharInput((char)u);
	//			return true;
	//		}
	//	}
	//	return false;
	//}

	void update(float sec)
	{
		if (!isActive)return;

		cursorBlinkTimer += sec;
		if (cursorBlinkTimer >= 0.53f)
		{
			cursorVisible = !cursorVisible;
			cursorBlinkTimer = 0;
		}

		char display[INPUT_MAX + 8];
		display[0] = '\0';
		appendStr(display, sizeof(display), PROMPT);
		appendStr(display, sizeof(display), inputBuf);
		if (cursorVisible)
		{
			appendStr(display, sizeof(display), "|");
		}
		inputText.setString(display);

		//float cursorX = 8.f + (float)(PROMPT_LEN + inputLen) * CHAR_W;
		//cursorText.setPosition(cursorX, inputLineY);
		//cursorText.setFillColor(cursorVisible ? sf::Color(0, 255, 100) : sf::Color(0, 0, 0, 0));
		//	

		for (int i = 0; i < OUTPUT_LINES; i++)
		{
			int indx = (nextOutput - outputCount + i + OUTPUT_LINES * 2) % OUTPUT_LINES;
			outputText[i].setString(i < outputCount ? outputLines[indx] : "");
		}
	}

	void render(sf::RenderWindow& window)
	{
		if (!isActive)return;

		if (texLoaded)
		{
			window.draw(panelSp);
			window.draw(inputBoxSp);
		}
		window.draw(headerText);
		for (int i = 0; i < OUTPUT_LINES; i++)
		{
			window.draw(outputText[i]);

		}
		window.draw(inputText);
		//window.draw(cursorText);
	}

	void toggle() 
	
	{ 
		isActive = !isActive;
		if (isActive)clearInput();
	}

	void close()
	{
		isActive = false;
		clearInput();
	}

	bool isOpen()const { return isActive; }

	void clearInput()
	{
		inputBuf[0] = '\0';
		inputLen = 0;
		history.resetNav();
	}

	void appendToDisplay(const char* msg)
	{
		if (!msg)return;
		int total = 0;
		while (msg[total])total++;

		int start = 0;
		while (start <= total)
		{
			int end = start + (LINE_BUF_LEN - 2);;
			if (end > total)end = total;

			char line[LINE_BUF_LEN];
			int len = 0;
			for (int i = start; i < end; i++)
			{
				line[len++] = msg[i];
			}
			line[len] = '\0';
			copyStr(outputLines[nextOutput], line, LINE_BUF_LEN);
			nextOutput = (nextOutput + 1) % OUTPUT_LINES;
			if (outputCount < OUTPUT_LINES)outputCount++;
			start = end;
			if (start == total)break;
		}
	}


};


class RuntimeStats
{
public:
	int health;
	int ammo;
	int grenades;
	int lives;
	int score;
};

class RuntimeConnect
{
	GameRunTime* runtime;
	PlayerSoldier* soldier;
	int* score;
	RuntimeStats stats;
	bool bound;

	void pullFromPlayer()
	{
		if (!soldier)
			return;

		stats.health = soldier->getHealth();
		Firearm* f = soldier->getFireArm();
		stats.ammo = f ? f->getAmmo() : -1;
		//grenades

		if (score)stats.score = *score;


	}

	void pushToPlayer()
	{
		if (!soldier)return;

		if (stats.health < 0)stats.health = 0;
		if (stats.health > 100)stats.health = 100;
		soldier->getHealth() = stats.health;

		Firearm* f = soldier->getFireArm();
		if (f && stats.ammo >= 0)
		{
			f->setAmmo(stats.ammo);
		}
	}
};