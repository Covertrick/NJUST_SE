#include <bits\stdc++.h>
using namespace std;
//变量存放
vector<char> NFAstate;//寻找NFA状态
vector<char> NFAstateEdge;//寻找NFA状态之间的边
map<char, map<char, vector<char> > > NFAmp;//存储路径

struct eclosure {
	vector<char> eclosureState;
	bool isAccepting = false;
};
vector<eclosure> EclosureState;//寻找eclosure状态
map<int, map<char, vector<int> > > Eclosuremp;//eclosure存储路径
int eclosureTstate = 0;//设置闭包数目为0
//函数存放
//列举24个关键字、运算符、限定符写全，不一定会用完
//把关键字映射到24个字母上 剩下两个字母 y，z分别代表标识符 常量 1代表单目运算符 2代表双目运算符 3代表#
vector<string> Keywords = { "char", "double", "float", "int", "long", "short",
						   "struct", "void",                                                                                                           //数据类
						   "for", "do", "while", "break", "continue",                                                                                  //循环类
						   "if", "else", "goto", "switch", "case", "default", "return",                                                                //条件类
						   "const", "include", "main", "iostream" };                                                                                    //其他类
vector<string> MonocularOperators = { "+", "-", "*", "/", "!", "%", "~", "&", "|", "^", "=" };                                                           //单目运算符
vector<string> BinocularOperators = { "++", "--", "&&", "||", "<=", "!=", "==", ">=", "+=", "-=", "*=", "/=" };                                          //双目运算符
vector<string> Delimiters = { ",", "(", ")", "{", "}", ";", "<", ">", "#" };                                                                             //限定符
char Letters[27] = { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '_'}; //限定符
bool NFAstateCheck(char a) {
	for (int i = 0;i < NFAstate.size();i++) {
		if (a == NFAstate[i]) {
			return true;//在就return true
		}
	}
	return false;//不在就是false
}
bool NFAstateEdgeCheck(char a) {
	for (int i = 0;i < NFAstateEdge.size();i++) {
		if (a == NFAstateEdge[i]) {
			return true;//在就return true
		}
	}
	return false;//不在就是false
}
bool eclosureStateCheck(char a, eclosure e) {
	for (int i = 0;i < e.eclosureState.size();i++) {
		if (a == e.eclosureState[i]) {
			return true;//在就return true
		}
	}
	return false;//不在就是false
}
int eclosureStateVecCheck(eclosure e) {
	for (int i = 0; i < EclosureState.size(); i++) {
		// 直接通过 vector 的 == 运算符比较
		if (EclosureState[i].eclosureState == e.eclosureState) {
			return i; // 找到相等的 Eclosure，就返回 true
		}
	}
	return -1; // 没有找到相同的 Eclosure，返回 false
}

bool isInteger(char a)
{
	if (a >= '0' && a <= '9')
		return true;
	return false;
}
bool isLetter(char a)
{
	if (a >= 'a' && a <= 'z')
		return true;
	if (a >= 'A' && a <= 'Z')
		return true;
	return false;
}
int isKeyword(string a)
{
	for (int i = 0; i < Keywords.size(); i++)
	{
		if (a == Keywords[i])
			return i;
	}
	return -1;
	//也可以用迭代器和find函数，但是没必要。
}
bool isMonocularOperator(string a)
{
	for (int i = 0; i < MonocularOperators.size(); i++)
	{
		if (a == MonocularOperators[i])
			return true;
	}
	return false;
}
bool isBinocularOperator(string a)
{
	for (int i = 0; i < BinocularOperators.size(); i++)
	{
		if (a == BinocularOperators[i])
			return true;
	}
	return false;
}
bool isDelimiter(string a)
{
	for (int i = 0; i < Delimiters.size(); i++)
	{
		if (a == Delimiters[i])
			return true;
	}
	return false;
}
bool DFAcheck(string a) {
	int eclosureStart = 0;//开始状态是0
	for (int i = 0; i < a.length(); i++) {
		if (Eclosuremp[eclosureStart][a[i]].size() != 0) {
			eclosureStart = Eclosuremp[eclosureStart][a[i]][0];//跳转到下一个状态
		}
		else {
			return false; // 如果在过程中无法找到转换，则不是合法 token
		}
	}
	return EclosureState[eclosureStart].isAccepting; // 检查最终状态是否是接受状态
}

bool CreateNFA()//创建NFA
{
	ifstream fs("LexicalAnalysis.txt");

	if (fs.is_open()) {
		bool fbegin = false;
		string line;
		while (getline(fs, line)) {
			char state = line[0];

			if (NFAstateCheck(state) == false) {//如果不在NFAstate里面
				NFAstate.push_back(state);
			}//if (NFAstateCheck(state) == false)结束

			if (line.size() == 4) {//S->a或者S->@这种（@是空的意思
				//一个通过S 索引（a,终态）的mp
				NFAmp[state][line[3]].push_back('Z');
				if (NFAstateCheck('Z') == false) {//如果不在NFAstate里面
					NFAstate.push_back('Z');
				}//if (NFAstateCheck(state) == false)结束

				if (line[3] != '@') {
					if (NFAstateEdgeCheck(line[3]) == false) {//如果不在NFAstateEdge里面
						NFAstateEdge.push_back(line[3]);
					}
				}//if (line[3] != '@')结束

			}

			if (line.size() == 5) {//S->aA这种
				//一个通过S 索引（a,非终态）的mp
				NFAmp[state][line[3]].push_back(line[4]);

				if (NFAstateCheck(line[4]) == false) {//如果不在NFAstate里面
					NFAstate.push_back(line[4]);
				}

				if (line[3] != '@') {
					if (NFAstateEdgeCheck(line[3]) == false) {//如果不在NFAstateEdge里面
						NFAstateEdge.push_back(line[3]);
					}
				}//if (line[3] != '@')结束

			}
			//调试代码
			/*cout << "测试" << state << ' ' << line[3] << ' ';
			for (int i = 0;i < NFAmp[state][line[3]].size();i++) {
				cout << NFAmp[state][line[3]][i] << ' ';
			}
			cout << endl;*/

		}//while (getline(fs, line)) 结束

		//调试代码
		/*for (int i = 0;i < NFAstate.size();i++)
			cout << NFAstate[i] << ' ';
		cout << endl;
		for (int i = 0;i < NFAstateEdge.size();i++)
			cout << NFAstateEdge[i] << ' ';*/

		fs.close();
		return true;
	}//if (fs.is_open()) 结束

	return false;
}

eclosure CreateEclosure(eclosure e) {
	eclosure estart = e;
	for (int i = 0; i < estart.eclosureState.size(); i++) {//动态长度
		if (estart.eclosureState[i] == 'Z') {
			estart.isAccepting = true; // 如果包含 'Z'，标记为接受状态
		}
		if (NFAmp[estart.eclosureState[i]]['@'].size() != 0) {//如果可到达的点数量不为0
			for (int j = 0; j < NFAmp[estart.eclosureState[i]]['@'].size(); j++) {//遍历
				if (eclosureStateCheck(NFAmp[estart.eclosureState[i]]['@'][j], estart) == false) {//不在包内就添加
					estart.eclosureState.push_back(NFAmp[estart.eclosureState[i]]['@'][j]);
				}
			}
		}
	}
	return estart;
}

eclosure Createmove(eclosure e, char a) {
	eclosure estart = e;
	eclosure estart1;
	int estartLength = estart.eclosureState.size();//和CreateEclosure不一样，这里保持长度不变
	for (int i = 0;i < estartLength;i++) {
		if (NFAmp[estart.eclosureState[i]][a].size() != 0) {
			for (int j = 0;j < NFAmp[estart.eclosureState[i]][a].size();j++) {
				if (eclosureStateCheck(NFAmp[estart.eclosureState[i]][a][j], estart1) == false) {
					estart1.eclosureState.push_back(NFAmp[estart.eclosureState[i]][a][j]);
				}
			}
		}
	}
	return estart1;
}


bool CreateTset() {
	eclosure estart;//创建eclosure（0）
	estart.eclosureState.push_back(NFAstate[0]);
	estart = CreateEclosure(estart);
	sort(estart.eclosureState.begin(), estart.eclosureState.end());
	EclosureState.push_back(estart);
	eclosureTstate++;//闭包数加一

	for (int i = 0;i < EclosureState.size();i++) {//动态遍历T0到Tn
		//调试代码
		/*cout << "T" << i << endl;*/
		for (int j = 0;j < NFAstateEdge.size();j++) {//遍历终结符
			//创建eclosure（move（Ti，a））
			eclosure enew = CreateEclosure(Createmove(EclosureState[i], NFAstateEdge[j]));
			sort(enew.eclosureState.begin(), enew.eclosureState.end());

			//测试代码
			/*cout << NFAstateEdge[j] << ' ' << eclosureStateVecCheck(enew)<<' ';
			for (int k = 0;k < enew.eclosureState.size();k++) {
				cout << enew.eclosureState[k] << ' ';
			}
			cout << endl;*/

			if (eclosureStateVecCheck(enew) == -1) {
				EclosureState.push_back(enew);
				eclosureTstate++;
			}
			int tmp = eclosureStateVecCheck(enew);
			Eclosuremp[i][NFAstateEdge[j]].push_back(tmp);//存储路径
			//测试代码
			/*cout << i << ' ' << NFAstateEdge[j] << ' ' << Eclosuremp[i][NFAstateEdge[j]][0] << endl;*/
		}//for (int j = 0;j < NFAstateEdge.size();j++) 结束
		//测试代码
		//cout << endl;
	}
	return true;
}


void slove()
{
	ofstream Processfs("LexicalAnalysisProcess.txt");
	Processfs << "  token内容      类别          行号\n";
	cout << "\n  token内容      类别          行号\n";
	ofstream ofs("SyntaxAnalysisSourceProgram.txt");
	ifstream fs("LexicalAnalysisSourceProgram.txt");
	if (fs.is_open() && ofs.is_open())
	{
		string line;
		int lineNum = 0; //代码所在行数
		while (getline(fs, line))
		{
			lineNum++;
			for (int i = 0; i < line.length();)
			{
				string checkStr = "";
				if (isInteger(line[i]))
				{
					checkStr += line[i];
					i++;
					// while (isInteger(line[i]) || isLetter(line[i]) || line[i] == '.' || line[i] == '+' || line[i] == '-')
					while (line[i] != ' ' && line[i] != '\n' && line[i] != '\t' && line[i] != '\0')
					{
						checkStr += line[i];
						i++;
					}
					if (DFAcheck(checkStr))
					{
						ofs << 'z';
						cout << left << setw(15) << checkStr << " 常量            " << lineNum << endl;
						Processfs << left << setw(15) << checkStr << " 常量            " << lineNum << endl;
					}
					else
					{
						cout << "\033[31m" << left << setw(15) << checkStr << " 非法常量        " << lineNum << "\033[0m" << endl;
						Processfs << left << setw(15) << checkStr << " 非法常量        " << lineNum  << endl;
					}
				}
				else if (isLetter(line[i]) || line[i] == '_')
				{
					checkStr += line[i];
					i++;
					// while (isLetter(line[i]) || isInteger(line[i]) || line[i] == '_')
					string checkStr1;
					checkStr1 = line[i];
					while (line[i] != ' ' && line[i] != '\n' && line[i] != '\t' && line[i] != '\0'&& isMonocularOperator(checkStr1) == false)
					{
						checkStr += line[i];
						//测试代码
						//cout << checkStr << " " << isMonocularOperator(checkStr1) << "!!!!!" << endl;
						i++;
						checkStr1 = line[i];
					}
					
					if (isKeyword(checkStr) != -1)
					{
						ofs << Letters[isKeyword(checkStr)];
						cout << left << setw(15) << checkStr << " 关键字          " << lineNum << endl;
						Processfs << left << setw(15) << checkStr << " 关键字          " << lineNum << endl;
					}
					else
					{
						if (DFAcheck(checkStr))
						{
							ofs << 'y';
							cout << left << setw(15) << checkStr << " 标识符          " << lineNum << endl;
							Processfs << left << setw(15) << checkStr << " 标识符          " << lineNum << endl;
						}
						else
						{
							cout << "\033[31m" << left << setw(15) << checkStr << " 非法标识符      " << lineNum << "\033[0m" << endl;
							Processfs << left << setw(15) << checkStr << " 非法标识符      " << lineNum  << endl;
						}
					}
				}
				checkStr = line[i]; //这样能将char转化为string
				if (isDelimiter(checkStr))
				{
					i++;
					if (checkStr == "#")
						ofs << 3;
					else
						ofs << checkStr;
					cout << left << setw(15) << checkStr << " 限定符          " << lineNum << endl;
					Processfs << left << setw(15) << checkStr << " 限定符          " << lineNum << endl;
				}
				else if (isMonocularOperator(checkStr))
				{
					i++;
					string tempCheckStr = checkStr;
					tempCheckStr += line[i];
					if (isBinocularOperator(tempCheckStr))
					{
						i++;
						ofs << 2;
						cout << left << setw(15) << tempCheckStr << " 双目运算符      " << lineNum << endl;
						Processfs << left << setw(15) << tempCheckStr << " 双目运算符      " << lineNum << endl;
					}
					else
					{
						if (checkStr == "=")
							ofs << '=';
						else
							ofs << 1;
						cout << left << setw(15) << checkStr << " 单目运算符      " << lineNum << endl;
						Processfs << left << setw(15) << checkStr << " 单目运算符      " << lineNum << endl;
					}
				}
				else if (isInteger(line[i]) == false&&isLetter(line[i]) == false&& line[i] != ' ' && line[i] != '\n' && line[i] != '\t') {
					i++;
					cout << "\033[31m" << left << setw(15) << checkStr << " 非法字符        " << lineNum << "\033[0m" << endl;
					Processfs << left << setw(15) << checkStr << " 非法字符        " << lineNum << endl;
				}
				
				if (line[i] == ' ' || line[i] == '\n' || line[i] == '\t')
					i++;
			}
		}
		fs.close();
		ofs.close();
	}
}
//测试函数
//测试Tset
void TsetShow() {//测试Tset
	for (int i = 0;i < EclosureState.size();i++) {//遍历T0到Tn
		cout << "T" << i << "状态非终结符：";
		for (int j = 0;j < EclosureState[i].eclosureState.size();j++) {
			cout << EclosureState[i].eclosureState[j] << ' ';
		}
		cout << endl;
	}
	for (int i = 0;i < EclosureState.size();i++) {//遍历T0到Tn
		cout << endl << "T" << i << ':' << endl;
		for (int j = 0;j < NFAstateEdge.size();j++) {//遍历终结符

			cout << 'T' << i << "经过" << NFAstateEdge[j] << "转到" << Eclosuremp[i][NFAstateEdge[j]][0] << "状态" << endl;
		}//for (int j = 0;j < NFAstateEdge.size();j++) 结束

	}
}

int main() {
	bool CreateNFAcheck = CreateNFA();
	bool CreatTsetcheck = CreateTset();
	//测试代码
	TsetShow();
	slove();
	return 0;
}

//测试CreateEclosure的代码
//eclosure e;
//e.eclosureState.push_back('B');
//e = CreateEclosure(e);
//for (int i = 0;i < e.eclosureState.size();i++) {
//	cout << e.eclosureState[i] << ':';
//	for (int j = 0;j < NFAmp[e.eclosureState[i]]['@'].size();j++) {
//		cout << NFAmp[e.eclosureState[i]]['@'][j] << ' ';
//	}
//	cout << endl;
//}
//测试Createmove的代码
/*eclosure e;
e.eclosureState.push_back('S');
e = Createmove(e,'0');
for (int i = 0;i < e.eclosureState.size();i++) {
	cout << e.eclosureState[i] << ':';
	for (int j = 0;j < NFAmp[e.eclosureState[i]]['0'].size();j++) {
		cout << NFAmp[e.eclosureState[i]]['0'][j] << ' ';
	}
	cout << endl;
}*/