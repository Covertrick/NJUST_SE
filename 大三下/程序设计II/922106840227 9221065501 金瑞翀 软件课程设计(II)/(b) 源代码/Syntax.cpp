#include<bits/stdc++.h>
using namespace std;
struct Grammar
{
    string grammerSentence;            //文法
    vector<char> searchFront; //向前搜索符
    vector<char> pointIndex;              //·的下标 在第几个字符后面（把S->先放进去所以起始size是3）
    int sentenceNum;               //第几个文法
    bool ifUse = false;            //判断是否是终结态
    int ifInferEmpty = -1;      //该文法能否推导出空 0代表不能 1代表能 -1代表还没确定
};

vector<Grammar> Grammars;//拓广文法
vector<char> Terminal;//终结符集合
vector<char> Nonterminal;//非终结符集合
map<char, vector<Grammar> > GrammarMap;//文法映射表

struct FirstAlpha//每个非终结符的first集合
{
    vector<char> firstSet; //first集合
    int isEmpty = -1; //该文法能否推导出空 0代表不能 1代表能 -1代表还没确定
};
map<char, FirstAlpha> FirstSet;//非终结符的first集合
vector<char> VisitedNonterminal;//存储已经遍历过的非终结符

struct StateI {//LR(1)状态集
    vector<Grammar> Igrammars;//状态包含的文法
    bool Finish = false;     //判断是否是终结态
};
int StateInum = 0;
vector<StateI> IStates;//所有状态
map<int, map<char, vector<int> > >Statesmp;//状态转换图(ACTION+GOTO)
map<int, map<char, vector<char> > >Statesmprs;//状态转换图(ACTION+GOTO)判断是Rn还是Sn

map<int, vector<string> >LexicalProcess;//存放词法分析的结果
int LexicalProcesslinecount = 0;

ofstream Processfs("SyntaxAnalysisProcess.txt");
bool Terminalcheck(char c) {//判断是否在终结符里面
    for (int i = 0; i < Terminal.size(); i++) {
        if (c == Terminal[i]) {
            return true;
        }
    }
    return false;
}
bool Nonterminalcheck(char c) {//判断是否在非终结符里面
    for (int i = 0; i < Nonterminal.size(); i++) {
        if (c == Nonterminal[i]) {
            return true;
        }
    }
    return false;
}
//判断在不在该非终结符的first集合里面
bool TerminalFirstAlphacheck(char a, FirstAlpha m) {
    for (int i = 0;i < m.firstSet.size();i++) {
        if (a == m.firstSet[i]) {
            return true;
        }
    }
    return false;
}
bool VisitedNonterminalcheck(char a) {
    for (int i = 0;i < VisitedNonterminal.size();i++) {//检查是不是已经遍历过该非终结符
        if (a == VisitedNonterminal[i])
            return true;
    }
    return false;
}
bool IStateVectorcheck(char a, vector<char> v) {
    for (int i = 0;i < v.size();i++) {
        if (a == v[i])
            return true;
    }
    return false;
}
int IStatescheck(StateI statei) {
    for (int i = 0; i < IStates.size(); i++) {
        if (statei.Igrammars.size() == IStates[i].Igrammars.size()) {
            bool check = true; // 假设相等
            for (int j = 0; j < statei.Igrammars.size(); j++) {
                // 比较 grammerSentence
                if (statei.Igrammars[j].grammerSentence != IStates[i].Igrammars[j].grammerSentence) {
                    check = false;
                    break;
                }

                // 比较 pointIndex
                if (statei.Igrammars[j].pointIndex.size() != IStates[i].Igrammars[j].pointIndex.size()) {
                    check = false;
                    break;
                }

                // 排序后比较 searchFront
                for (int k = 0; k < statei.Igrammars[j].searchFront.size(); k++) {
                    if (statei.Igrammars[j].searchFront[k] != IStates[i].Igrammars[j].searchFront[k]) {
                        check = false;
                        break;
                    }
                }

                if (!check) {
                    break;
                }
            }

            if (check) {
                return i; // 找到相同的 StateI
            }
        }
    }
    return -1; // 没有找到相同的 StateI
}

void getGrammar()
{
    
ifstream fs("SyntaxAnalysisGrammar.txt");
    if (fs.is_open())
    {
        string line;
        int num = 0;
        while (getline(fs, line))
        {
            if (num == 0) {//拓广文法 $->S
                string s = "$->";
                s += line[0];
                Grammar g;
                g.grammerSentence = s;
                g.searchFront.push_back('#');
                g.sentenceNum = num;
                for (int i = 0;i < 3;i++) {
                    g.pointIndex.push_back(s[i]);
                }
                Grammars.push_back(g);
            }
            num++;//正常计算
            Grammar g;
            g.grammerSentence = line;
            g.searchFront.push_back('#');
            g.sentenceNum = num;
            int tmp = 0;
            for (;tmp < 3;tmp++) {
                g.pointIndex.push_back(line[tmp]);
                if (line[tmp] >= 'A' && line[tmp] <= 'Z') {
                    if (Nonterminalcheck(line[tmp]) == false) {
                        Nonterminal.push_back(line[tmp]);
                    }
                }
            }
            if (line[3] == '@') {//如果有空产生式
                g.ifInferEmpty = 1;//能推导出空
            }
            else if (line[3] > 'Z' || line[3] < 'A') {
                g.ifInferEmpty = 0;//不能推导出空
            }
            else {
                int tmpcp = 4;
                for (;tmpcp < line.length();tmpcp++) {
                    if (line[tmpcp] > 'Z' || line[tmpcp] < 'A') {
                        g.ifInferEmpty = 0;//不能推导出空
                    }
                }
            }
            for (;tmp < line.length();tmp++) {//判断终结符

                if (line[tmp] > 'Z' || line[tmp] < 'A') {//判断终结符
                    if (Terminalcheck(line[tmp]) == false) {
                        Terminal.push_back(line[tmp]);
                    }
                }

                if (line[tmp] >= 'A' && line[tmp] <= 'Z') {//判断非终结符
                    if (Nonterminalcheck(line[tmp]) == false) {
                        Nonterminal.push_back(line[tmp]);
                    }
                }
            }

            Grammars.push_back(g);
            GrammarMap[line[0]].push_back(g);//放入对应文法映射表
        }
        fs.close();
    }

}


//计算NonterminalA的First集合
FirstAlpha FirstSetCalculate(char NonterminalA) {
    bool emptycheck = false;
    vector<string> Grammarcopy;
    for (int j = 0;j < GrammarMap[NonterminalA].size();j++) {//NonterminalA的所有文法
        //调试代码  
        //cout << "大循环没问题:"<< GrammarMap[NonterminalA][j].grammerSentence<<' ' << GrammarMap[NonterminalA][j].ifInferEmpty << endl;
        if (GrammarMap[NonterminalA][j].ifInferEmpty == 0) {//当不能推导出空时形如S->as时
            for (int t = 3;t < GrammarMap[NonterminalA][j].grammerSentence.length();t++) {//从ABs循环

                //如果遍历到终结符(递归终止条件）
                if (GrammarMap[NonterminalA][j].grammerSentence[t] < 'A' || GrammarMap[NonterminalA][j].grammerSentence[t] > 'Z') {
                    if (TerminalFirstAlphacheck(GrammarMap[NonterminalA][j].grammerSentence[t], FirstSet[NonterminalA]) == false) {
                        //把它存进该非终结符的first集合
                        FirstSet[NonterminalA].firstSet.push_back(GrammarMap[NonterminalA][j].grammerSentence[t]);
                        break;//结束遍历
                    }
                }
                if (GrammarMap[NonterminalA][j].grammerSentence[t] == NonterminalA) {//如果存在A->BAa
                    Grammarcopy.push_back(GrammarMap[NonterminalA][j].grammerSentence);
                    break;//直接退出去
                }
                if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == 1) {//如果A的First有空
                    emptycheck = true;
                    FirstSet[NonterminalA].isEmpty = 1;
                }
                else if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == 0) {//如果A的First没有空
                    for (int k = 0;k < FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].firstSet.size();k++) {//把A的每个First集加进来
                        if (TerminalFirstAlphacheck(FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].firstSet[k], FirstSet[NonterminalA]) == false) {
                            //把它存进该非终结符的first集合
                            FirstSet[NonterminalA].firstSet.push_back(FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].firstSet[k]);
                        }
                    }
                    break;//然后结束掉
                }
                else if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == -1) {//如果A也不确定(这里不会存在A->Aa且A包含空的情况)
                    //递归获取first集合
                    FirstAlpha tmp;
                    if (VisitedNonterminalcheck(GrammarMap[NonterminalA][j].grammerSentence[t]) == false) {
                        tmp = FirstSetCalculate(GrammarMap[NonterminalA][j].grammerSentence[t]);
                    }
                    else {
                        tmp = FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]];
                    }

                    if (tmp.isEmpty == 1) {//如果为空
                        FirstSet[NonterminalA].isEmpty = 1;
                    }
                    else if (tmp.isEmpty == 0) {//如果不为空
                        for (int l = 0;l < tmp.firstSet.size();l++) {
                            if (TerminalFirstAlphacheck(tmp.firstSet[l], FirstSet[NonterminalA]) == false) {
                                //把它存进该非终结符的first集合
                                FirstSet[NonterminalA].firstSet.push_back(tmp.firstSet[l]);
                            }
                        }
                        break;
                    }
                }//else if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == -1)结束

            }//for (int t = 3;t < GrammarMap[NonterminalA][j].grammerSentence.length();t++)循环结束
        }
        else if (GrammarMap[NonterminalA][j].ifInferEmpty == 1) {//当可以推导出空时形如S->@时
            emptycheck = true;
            FirstSet[NonterminalA].isEmpty = 1;
        }
        else if (GrammarMap[NonterminalA][j].ifInferEmpty == -1) {//当不确定形如S->ABs时,才需要进入循环
            for (int t = 3;t < GrammarMap[NonterminalA][j].grammerSentence.length();t++) {//从ABs循环

                //如果遍历到终结符(递归终止条件）
                if (GrammarMap[NonterminalA][j].grammerSentence[t] < 'A' || GrammarMap[NonterminalA][j].grammerSentence[t] > 'Z') {
                    if (TerminalFirstAlphacheck(GrammarMap[NonterminalA][j].grammerSentence[t], FirstSet[NonterminalA]) == false) {
                        //把它存进该非终结符的first集合
                        FirstSet[NonterminalA].firstSet.push_back(GrammarMap[NonterminalA][j].grammerSentence[t]);
                        break;//结束遍历
                    }
                }
                if (GrammarMap[NonterminalA][j].grammerSentence[t] == NonterminalA) {//如果存在A->BAa
                    Grammarcopy.push_back(GrammarMap[NonterminalA][j].grammerSentence);
                    break;//直接退出去
                }
                if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == 1) {//如果A的First有空
                    emptycheck = true;
                    FirstSet[NonterminalA].isEmpty = 1;
                }
                else if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == 0) {//如果A的First没有空
                    for (int k = 0;k < FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].firstSet.size();k++) {//把A的每个First集加进来
                        if (TerminalFirstAlphacheck(FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].firstSet[k], FirstSet[NonterminalA]) == false) {
                            //把它存进该非终结符的first集合
                            FirstSet[NonterminalA].firstSet.push_back(FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].firstSet[k]);
                        }
                    }
                    break;//然后结束掉
                }
                else if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == -1) {//如果A也不确定(这里不会存在A->Aa且A包含空的情况)
                    //递归获取first集合
                    FirstAlpha tmp;
                    if (VisitedNonterminalcheck(GrammarMap[NonterminalA][j].grammerSentence[t]) == false) {
                        tmp = FirstSetCalculate(GrammarMap[NonterminalA][j].grammerSentence[t]);
                    }
                    else {
                        tmp = FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]];
                    }

                    if (tmp.isEmpty == 1) {//如果为空
                        FirstSet[NonterminalA].isEmpty = 1;
                    }
                    else if (tmp.isEmpty == 0) {//如果不为空
                        for (int l = 0;l < tmp.firstSet.size();l++) {
                            if (TerminalFirstAlphacheck(tmp.firstSet[l], FirstSet[NonterminalA]) == false) {
                                //把它存进该非终结符的first集合
                                FirstSet[NonterminalA].firstSet.push_back(tmp.firstSet[l]);
                            }
                        }
                        break;
                    }
                }//else if (FirstSet[GrammarMap[NonterminalA][j].grammerSentence[t]].isEmpty == -1)结束

            }//for (int t = 3;t < GrammarMap[NonterminalA][j].grammerSentence.length();t++)循环结束
        }

    }//for (int j = 0;j < GrammarMap[Nonterminal[i]].size();j++)结束

    if (emptycheck == true) {//如果判断first包含有空
        FirstSet[NonterminalA].isEmpty = 1;
    }
    else if (emptycheck == false) {
        FirstSet[NonterminalA].isEmpty = 0;
    }
    for (int i = 0;i < Grammarcopy.size();i++) {//遍历每一个存有A->BAs这种的句子
        for (int j = 3;j < Grammarcopy[i].length();j++) {
            //先判断A ->A的情况
            if (Grammarcopy[i][j] == NonterminalA) {
                if (FirstSet[NonterminalA].isEmpty == 1) {//如果能推导出空就忽略
                }
                else if (FirstSet[NonterminalA].isEmpty == 0) {//不能推导出空A->Aa句子就没有用了，直接break
                    break;
                }
            }
            else {
                if (Grammarcopy[i][j] < 'A' || Grammarcopy[i][j] > 'Z') {//如果是终结符
                    if (TerminalFirstAlphacheck(Grammarcopy[i][j], FirstSet[NonterminalA]) == false) {
                        //把它存进该非终结符的first集合
                        FirstSet[NonterminalA].firstSet.push_back(Grammarcopy[i][j]);
                        break;//结束遍历
                    }
                }
                else {
                    FirstAlpha tmp;
                    if (VisitedNonterminalcheck(Grammarcopy[i][j]) == false) {
                        tmp = FirstSetCalculate(Grammarcopy[i][j]);
                    }
                    else {
                        tmp = FirstSet[Grammarcopy[i][j]];
                    }

                    if (tmp.isEmpty == 1) {//如果为空
                        FirstSet[NonterminalA].isEmpty = 1;
                    }
                    else if (tmp.isEmpty == 0) {//如果不为空
                        for (int l = 0;l < tmp.firstSet.size();l++) {
                            if (TerminalFirstAlphacheck(tmp.firstSet[l], FirstSet[NonterminalA]) == false) {
                                //把它存进该非终结符的first集合
                                FirstSet[NonterminalA].firstSet.push_back(tmp.firstSet[l]);
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
    if (VisitedNonterminalcheck(NonterminalA) == false) {
        VisitedNonterminal.push_back(NonterminalA);
    }
    return FirstSet[NonterminalA];//递归return

}
void FirstSetCreate() {
    for (int i = 0;i < Nonterminal.size();i++) {
        if (VisitedNonterminalcheck(Nonterminal[i]) == false) {
            FirstAlpha t;
            t = FirstSetCalculate(Nonterminal[i]);
            //测试代码
            //cout << Nonterminal[i]<<' '<< t.firstSet.size() << ' ' << t.isEmpty << endl;
            VisitedNonterminal.push_back(Nonterminal[i]);
        }

    }//for (int i = 0;i < Nonterminal.size();i++) 结束
}

//计算In move a之后的In+1
StateI stateiCalculate(char a, StateI state) {
    StateI statei;
    for (int k = 0;k < state.Igrammars.size();k++) {//遍历Ii的文法

        int pointlocation = state.Igrammars[k].pointIndex.size();//点的位置（A->a·A;则pointIndex = 4）
        if (pointlocation < state.Igrammars[k].grammerSentence.length()) {//避免越界
            if (state.Igrammars[k].grammerSentence[pointlocation] == a) {//等于对应终结符则点后移
                //放入新状态中
                statei.Igrammars.push_back(state.Igrammars[k]);
                //点的位置后移
                statei.Igrammars[statei.Igrammars.size() - 1].pointIndex.push_back(state.Igrammars[k].grammerSentence[pointlocation]);
            }
        }

    }//for (int k = 0;k < IStates[i].Igrammars.size();k++)结束
    //调试代码
    /*for (int i = 0;i < statei.Igrammars.size();i++) {
        cout << statei.Igrammars[i].grammerSentence << ' ' << "点的位置在" << statei.Igrammars[i].pointIndex.size() << endl;
    }*/

    for (int l = 0;l < statei.Igrammars.size();l++) {//动态遍历statei
        //测试代码
        //cout << statei.Igrammars[l].pointIndex.size() << "   " << statei.Igrammars[l].grammerSentence.length() << endl;
        //如果·不在句尾
        if (statei.Igrammars[l].pointIndex.size() != statei.Igrammars[l].grammerSentence.length()) {
            char check = statei.Igrammars[l].grammerSentence[statei.Igrammars[l].pointIndex.size()];//确定点后面的字符
            //测试代码
            //cout << "确定字符为：" << check << endl;
            //确定first集合
            //求新的向前搜索符
            vector<char> newsearchFront;
            //·初始位置后一位
            int ipointlocation = statei.Igrammars[l].pointIndex.size() + 1;
            //判断新的向前搜索符
            int emptycheck = -1;
            while (emptycheck != 0) {
                char alpha;
                //如果·后一位不在句尾  A->aA·
                if (ipointlocation != statei.Igrammars[l].grammerSentence.length()) {
                    alpha = statei.Igrammars[l].grammerSentence[ipointlocation];
                }
                //如果·在句尾  A->aA·
                if (ipointlocation == statei.Igrammars[l].grammerSentence.length()) {
                    //遍历向前搜索符，如果不在newsearchFront则添加
                    for (int i = 0;i < statei.Igrammars[l].searchFront.size();i++) {
                        if (IStateVectorcheck(statei.Igrammars[l].searchFront[i], newsearchFront) == false) {
                            newsearchFront.push_back(statei.Igrammars[l].searchFront[i]);
                        }
                    }
                    emptycheck = 0;
                }//如果·在句中  A->aB·a
                else if (alpha < 'A' || alpha>'Z') {
                    newsearchFront.push_back(alpha);
                    emptycheck = 0;
                }//如果·在句中  A->a·Ba
                else if (alpha >= 'A' || alpha <= 'Z') {
                    if (FirstSet[alpha].isEmpty == 0) {//如果对应的B不能推导出空则全部放入
                        for (int i = 0;i < FirstSet[alpha].firstSet.size();i++) {
                            if (IStateVectorcheck(FirstSet[alpha].firstSet[i], newsearchFront) == false) {
                                newsearchFront.push_back(FirstSet[alpha].firstSet[i]);
                            }
                        }
                    }
                }
                ipointlocation++;
            }//while (emptycheck != 0) 结束
            //添加文法
            if (check <= 'Z' && check >= 'A') {//如果check是非终结符
                for (int k = 0;k < Grammars.size();k++) {//遍历Ii的文法
                    if (Grammars[k].grammerSentence[0] == check) {//等于对应终结符则点后移
                        //放入新状态中
                        statei.Igrammars.push_back(Grammars[k]);
                        //新状态的first集改变
                        statei.Igrammars[statei.Igrammars.size() - 1].searchFront = newsearchFront;
                    }
                }//for (int k = 0;k < IStates[i].Igrammars.size();k++)结束
            }
        }
    }//for (int l = 0;l < statei.Igrammars.size();l++) {//动态遍历statei结束
    return statei;
}
//求In状态集合
void IStatesCreate() {

    if (StateInum == 0) {
        StateI statei;
        statei.Igrammars.push_back(Grammars[0]);
        statei.Igrammars.push_back(Grammars[1]);
        IStates.push_back(statei);
        StateInum++;
    }
    for (int i = 0;i < IStates.size();i++) {//动态遍历所有状态

        //判断终结态+rn
        for (int j = 0;j < IStates[i].Igrammars.size();j++) {
            if (IStates[i].Igrammars[j].grammerSentence.size() == IStates[i].Igrammars[j].pointIndex.size()) {
                IStates[i].Finish = true;//是终结态

                for (int k = 0;k < IStates[i].Igrammars[j].searchFront.size();k++) {
                    Statesmp[i][IStates[i].Igrammars[j].searchFront[k]].push_back(IStates[i].Igrammars[j].sentenceNum);
                    Statesmprs[i][IStates[i].Igrammars[j].searchFront[k]].push_back('r');
                }
            }
        }
        vector<char>StateTerminal;
        vector<char>StateNonterminal;
        //测试代码
        //cout << "现在循环下标为:" << i << ' ' << IStates.size() << endl;

        for (int j = 0;j < IStates[i].Igrammars.size();j++) {//填充Ii的终结符与非终结符
            int pointlocation = IStates[i].Igrammars[j].pointIndex.size();//点的位置（A->a·A;则pointIndex = 4）
            if (IStates[i].Igrammars[j].grammerSentence[pointlocation] < 'A' || IStates[i].Igrammars[j].grammerSentence[pointlocation] > 'Z') {//放入In非终结符里面
                if (IStateVectorcheck(IStates[i].Igrammars[j].grammerSentence[pointlocation], StateNonterminal) == false) {
                    StateNonterminal.push_back(IStates[i].Igrammars[j].grammerSentence[pointlocation]);
                }
            }
            else {
                if (IStateVectorcheck(IStates[i].Igrammars[j].grammerSentence[pointlocation], StateTerminal) == false) {
                    StateTerminal.push_back(IStates[i].Igrammars[j].grammerSentence[pointlocation]);//放入In非终结符里面
                }

            }
        }//for (int j = 0;j < IStates[i].Igrammars.size();j++)结束

        //测试代码
        /*cout << "I" << i << "非终结符集合为：";
        for (int j = 0;j < StateNonterminal.size();j++) {
            cout << StateNonterminal[j] << ' ';
        }
        cout <<endl<< "I" << i << "终结符集合为：";
        for (int j = 0;j < StateTerminal.size();j++) {
            cout << StateTerminal[j] << ' ';
        }
        cout << endl;*/
        //测试代码结束
        //map<int,map<char,vector<int> > >Statesmp;//状态转换图(ACTION+GOTO)
        for (int j = 0;j < StateTerminal.size();j++) {//move非终结符创建对应的ACTION
            StateI statei;
            //递归
            statei = stateiCalculate(StateTerminal[j], IStates[i]);
            if (IStatescheck(statei) == -1 && statei.Igrammars.size() != 0) {
                IStates.push_back(statei);
            }
            //存入ACTION表中
            Statesmp[i][StateTerminal[j]].push_back(IStatescheck(statei));
            Statesmprs[i][StateTerminal[j]].push_back('s');

        }
        for (int j = 0;j < StateNonterminal.size();j++) {//move终结符创建对应的ACTION
            StateI statei;
            //递归
            statei = stateiCalculate(StateNonterminal[j], IStates[i]);
            if (IStatescheck(statei) == -1 && statei.Igrammars.size() != 0) {
                IStates.push_back(statei);
            }
            //存入GOTO表中
            Statesmp[i][StateNonterminal[j]].push_back(IStatescheck(statei));
            Statesmprs[i][StateNonterminal[j]].push_back('s');
        }
    }//for (int i = 0;i < IStates.size();i++)结束
}
void showGrammar() {
    
    
    cout << "终结符集合为：";
    Processfs << "终结符集合为：";
    for (int i = 0; i < Terminal.size(); i++) {
        cout << Terminal[i] << " ";
        Processfs << Terminal[i] << " ";
    }
    cout << endl;
    Processfs << endl;
    cout << "非终结符集合为：";
    Processfs << "非终结符集合为：";
    for (int i = 0; i < Nonterminal.size(); i++) {
        cout << Nonterminal[i] << " ";
        Processfs << Nonterminal[i] << " ";
    }
    cout << endl;
    cout << "-----------------------------------" << endl;
    cout << "拓广文法为：" << endl;
    Processfs << endl;
    Processfs << "-----------------------------------" << endl;
    Processfs << "拓广文法为：" << endl;
    for (int i = 0; i < Grammars.size(); i++) {
        cout << '(' << i << ')';
        Processfs << '(' << i << ')';
        if (i < 10) {
            cout << ' ';
            Processfs << ' ';
        }
            

        cout << "    " << left << setw(14) << Grammars[i].grammerSentence << ' ' << "搜索符为：";
        Processfs << "    " << left << setw(14) << Grammars[i].grammerSentence << ' ' << "搜索符为：";
        for (int j = 0; j < Grammars[i].searchFront.size(); j++) {
            cout << Grammars[i].searchFront[j] << " ";
            Processfs << Grammars[i].searchFront[j] << " ";
        }
        //测试代码
        //cout << Grammars[i].ifInferEmpty;
        cout << endl;
        Processfs << endl;
    }
    cout << "-----------------------------------" << endl;
    Processfs << "-----------------------------------" << endl;

}
void showFirstSet() {

    cout << "各个状态的First集合如下： " << endl;
    Processfs << "各个状态的First集合如下： " << endl;
    for (int i = 0;i < Nonterminal.size();i++) {
        cout << "First( " << Nonterminal[i] << " ) " << ": ";
        Processfs << "First( " << Nonterminal[i] << " ) " << ": ";
        for (int j = 0;j < FirstSet[Nonterminal[i]].firstSet.size();j++) {
            cout << FirstSet[Nonterminal[i]].firstSet[j] << ' ';
            Processfs << FirstSet[Nonterminal[i]].firstSet[j] << ' ';
        }
        if (FirstSet[Nonterminal[i]].isEmpty == 1) {
            cout << '@';
            Processfs << '@';
        }
        cout << endl;
        Processfs << endl;
    }
    cout << "-----------------------------------" << endl;
    Processfs << "-----------------------------------" << endl;

}
void showIStates() {
    for (int i = 0;i < IStates.size();i++) {
        cout << "I" << i << ":" << endl;
        Processfs << "I" << i << ":" << endl;
        for (int j = 0; j < IStates[i].Igrammars.size(); j++) {
            cout << '(' << j << ')';
            Processfs << '(' << j << ')';
            if (j < 10) {
                cout << ' ';
                Processfs << ' ';
            }
            string tmp = "";
            for (int s = 0;s < IStates[i].Igrammars[j].grammerSentence.length();s++) {
                tmp += IStates[i].Igrammars[j].grammerSentence[s];
                if (s == IStates[i].Igrammars[j].pointIndex.size() - 1) {
                    tmp += "·";
                }
            }
            cout << "    " << left << setw(14) << tmp << ' ' << "向前搜索符：";
            Processfs << "    " << left << setw(14) << tmp << ' ' << "向前搜索符：";
            for (int k = 0; k < IStates[i].Igrammars[j].searchFront.size(); k++) {
                cout << IStates[i].Igrammars[j].searchFront[k] << " ";
                Processfs << IStates[i].Igrammars[j].searchFront[k] << " ";
            }
            cout << endl;
            Processfs << endl;
        }
        cout << "------------------------------------" << endl;
        Processfs << "------------------------------------" << endl;
    }
}
void showACTIONGOTO() {

    Terminal.push_back('#');

    //分隔符数量
    int sumcol = 11 + Terminal.size() * 4 + Nonterminal.size() * 4 + 3;
    cout << endl;
    Processfs << endl;
    for (int i = 0;i < sumcol;i++) {
        cout << '-';
        Processfs << '-';
    }
    cout << endl;
    Processfs << endl;
    cout << "  States  ||";
    Processfs << "  States  ||";
    //ACTION的对齐
    int actionboard = Terminal.size() * 2 - 6;
    for (int i = 0;i < actionboard;i++) {
        cout << ' ';
        Processfs << ' ';
    }
    cout << left << setw(Terminal.size() * 4 - 1 - actionboard) << "ACTION" << "||";
    Processfs << left << setw(Terminal.size() * 4 - 1 - actionboard) << "ACTION" << "||";
    //GOTO的对齐
    int gotoboard = Nonterminal.size() * 2 - 4;
    for (int i = 0;i < gotoboard;i++) {
        cout << ' ';
        Processfs << ' ';
    }
    cout << left << setw(Nonterminal.size() * 4 - 1 - gotoboard) << "GOTO" << "||";
    Processfs << left << setw(Nonterminal.size() * 4 - 1 - gotoboard) << "GOTO" << "||";
    cout << endl;
    Processfs << endl;
    for (int i = 0;i < sumcol;i++) {
        cout << '-';
        Processfs << '-';
    }
    cout << endl;
    Processfs << endl;
    //第二行
    cout << "          " << "||";
    Processfs << "          " << "||";
    for (int j = 0;j < Terminal.size();j++) {
        cout << ' ' << "\033[1;34m" << Terminal[j] << "\033[0m" << ' ' << '|';
        Processfs << ' '  << Terminal[j]  << ' ' << '|';
    }
    cout << '|';
    Processfs << '|';
    for (int j = 0;j < Nonterminal.size();j++) {
        cout << ' ' << "\033[1;34m" << Nonterminal[j] << "\033[0m" << ' ' << '|';
        Processfs << ' '  << Nonterminal[j]  << ' ' << '|';
    }
    cout << '|';
    Processfs << '|';
    //分隔符
    cout << endl;
    Processfs << endl;
    for (int i = 0;i < sumcol;i++) {
        cout << '-';
        Processfs << '-';
    }
    cout << endl;
    Processfs << endl;
    for (int i = 0;i < IStates.size();i++) {
        cout << "    " << "\033[1;34m" << left << setw(6) << i << "\033[0m" << "||";
        Processfs << "    "  << left << setw(6) << i  << "||";
        for (int j = 0;j < Terminal.size();j++) {

            if (Statesmp[i][Terminal[j]].size() != 0) {
                if (i == 1) {
                    if (Statesmprs[i][Terminal[j]][0] == 'r') {
                        cout << "\033[1;33m" << "acc" << "\033[0m" << '|';
                        Processfs << "acc" << '|';
                    }
                }
                else {
                    if (Statesmprs[i][Terminal[j]][0] == 'r') {
                        cout << "\033[1;33m" << Statesmprs[i][Terminal[j]][0] << left << setw(2) << Statesmp[i][Terminal[j]][0] << "\033[0m" << '|';
                        Processfs  << Statesmprs[i][Terminal[j]][0] << left << setw(2) << Statesmp[i][Terminal[j]][0] << '|';
                    }
                    else {
                        cout << "\033[1;34m" << Statesmprs[i][Terminal[j]][0] << left << setw(2) << Statesmp[i][Terminal[j]][0] << "\033[0m" << '|';
                        Processfs  << Statesmprs[i][Terminal[j]][0] << left << setw(2) << Statesmp[i][Terminal[j]][0] << '|';
                    }
                }
            }
            else {
                cout << "   |";
                Processfs << "   |";
            }
        }
        cout << '|';
        Processfs << '|';
        for (int j = 0;j < Nonterminal.size();j++) {

            if (Statesmp[i][Nonterminal[j]].size() != 0) {
                cout << "\033[1;33m" << left << setw(3) << Statesmp[i][Nonterminal[j]][0] << "\033[0m" << '|';
                Processfs  << left << setw(3) << Statesmp[i][Nonterminal[j]][0]  << '|';
            }
            else {
                cout << "   |";
                Processfs << "   |";
            }
        }
        cout << '|';
        Processfs << '|';
        //分隔符
        cout << endl;
        Processfs << endl;
        for (int z = 0;z < sumcol;z++) {
            cout << '-';
            Processfs << '-';
        }
        cout << endl;
        Processfs << endl;
    }//for (int i = 0;i < IStates.size();i++)结束
}
bool checkWrong() {
    bool check = false;
    ifstream fs("LexicalAnalysisProcess.txt");

    if (fs.is_open()) {
        string line;
        getline(fs, line);//过滤表头
        
        while (getline(fs, line)) {
            for (int i = 0;i < line.length();i++) {
                string s = "";
                if (line[i] != ' ' && i < line.length()) {
                    while (line[i] != ' ' && i < line.length()) {
                        s += line[i];
                        i++;
                    }
                    if (line[i - 1] != ' ') {
                        LexicalProcess[LexicalProcesslinecount].push_back(s);
                    }
                    //测试代码
                    /*cout << s << ' ';*/
                    if (s.find("非法") != string::npos) {
                        check = true;
                    }
                }

            }//for (int i = 0;i < line.length();i++) 结束
            //测试代码
            /*cout << LexicalProcess[LexicalProcesslinecount].size() << endl;*/

            LexicalProcesslinecount++;
        }// while (getline(fs, line)) 结束

    }

    fs.close();
    return check;
}
//输出缺少类型
string soveWrongPromptjudge(string s) {
    string str = "";
    vector<string> Keywords1 = { "char", "double", "float", "int", "long", "short" };
    vector<string> Keywords2 = { "struct", "void" };
    vector<string> Keywords3 = { "for", "do", "while", "break", "continue" };
    vector<string> Keywords4 = { "if", "else", "goto", "switch", "case", "default", "return" };
    vector<string> Keywords5 = { "const", "include", "main", "iostream" };
    if (s == "常量") {
        str = "限定符";
    }
    else if (s == "标识符") {
        str = "限定符或运算符";
    }
    else if (s == "单目运算符"|| s == "双目运算符"      || s == "case") {
        str = "常量";
    }
    else if (s == "#") {
        str = "include";
    }
    else if (s == "char" || s == "double" || s == "float" || s == "int" || s == "long" || s == "short"       || s == "struct" || s == "void") {
        str = "标识符";
    }
    else if (s == "for" || s == "goto" || s == "switch"   || s == "if"    || s == "main") {
        str = "(";
    }
    else if (s == "do") {
        str = "标识符";
    }
    else if (s == "break" || s == "continue") {
        str = ";";
    }
    else if (s == "else") {
        str = "{";
    }
    else if (s == "default" || s == "return") {
        str = "标识符或常量";
    }
    else if (s == "include") {
        str = "<";
    }
    else if (s == "iostream") {
        str = ">";
    }
    else if (s == "const") {
        str = "关键字";
    }
    return str;
}
//判断类型
string soveWrongPrompt(char ch)
{
    string str;
    vector<string> Keywords = { "char", "double", "float", "int", "long", "short",
                           "struct", "void",                                            //数据类
                           "for", "do", "while", "break", "continue",                   //循环类
                           "if", "else", "goto", "switch", "case", "default", "return", //条件类
                           "const", "include", "main", "iostream" };                     //其他类
    if (ch >= 'a' && ch <= 'z')
    {
        if (ch == 'z')
        {
            str = "常量";
        }
        else if (ch == 'y')
        {
            str = "标识符";
        }
        else
        {
            str = Keywords[ch - 'a'];
        }
    }
    else
    {
        if (ch == '1')
        {
            str = "单目运算符";
        }
        else if (ch == '2')
        {
            str = "双目运算符";
        }
        else if (ch == '3')
        {
            str = "#";
        }
        else
        {
            str = "标识符";
        }
    }
    return soveWrongPromptjudge(str);
}
void solve() {
    //表头
    int printcolnum = 30 + 65 + 55 + 20 + 8 + 6 + 12;
    cout << endl;
    Processfs << endl;
    for (int i = 0;i < printcolnum;i++) {
        cout << '-';
        Processfs << '-';
    }
    cout << endl;
    Processfs << endl;
    cout << left << setw(30) << "           符号栈" << "| ";
    cout << left << setw(65) << "                              状态栈" << "| ";
    cout << left << setw(55) << "                         输入符号串" << "| ";
    cout << left << setw(20) << "        动作" << "| ";
    cout << left << setw(8) << " ACTION" << "| ";
    cout << left << setw(6) << "GOTO" << "| " << endl;

    Processfs << left << setw(30) << "           符号栈" << "| ";
    Processfs << left << setw(65) << "                              状态栈" << "| ";
    Processfs << left << setw(55) << "                         输入符号串" << "| ";
    Processfs << left << setw(20) << "        动作" << "| ";
    Processfs << left << setw(8) << " ACTION" << "| ";
    Processfs << left << setw(6) << "GOTO" << "| " << endl;
    for (int i = 0;i < printcolnum;i++) {
        cout << '-';
        Processfs << '-';
    }
    cout << endl;
    Processfs << endl;
    ifstream fs("SyntaxAnalysisSourceProgram.txt");
    string Syntaxline;//获得符号串
    if (fs.is_open())
    {
        getline(fs, Syntaxline);
        fs.close();
    }

    vector<char> vecChar;   //符号栈
    vector<int> vecState; //状态栈
    int vecSyntaxcount = -1;  //输入符号串
    Syntaxline += '#';
    vecChar.push_back('#');
    vecState.push_back(0);

    bool finishanalysis = false;
    //错误终止输出判定
    bool unprint = false;
    while (!finishanalysis) {

        string action = "";
        vecSyntaxcount++;
        //测试代码
        /*cout << vecState[vecState.size() - 1] <<' '<< Syntaxline[vecSyntaxcount] <<' ' << Statesmp[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]].size()<<"||";
        for (int i = 0;i < Statesmp[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]].size();i++) {
            cout<< Statesmp[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]][i] <<' ';
        }
        cout << endl;*/

        //设置记录ACTION和GOTO状态的符号
        int ACTIONstate;
        char ACTIONstaters;
        int GOTOstatenum = 0;
        if (Statesmp[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]].size() > 0) {
            //下一个状态的rs和状态数字和判断字符
            int nextstate = Statesmp[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]][0];
            char nextstaters = Statesmprs[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]][0];
            char actionchar = Syntaxline[vecSyntaxcount];
            //赋值给记录ACTION和GOTO状态的符号便于输出
            ACTIONstate = nextstate;
            ACTIONstaters = nextstaters;

            //测试代码
            /*cout << "nextstate:" << nextstate << "    nextstaters:" << nextstaters << "   actionchar:" << actionchar << endl;*/
            if (nextstaters == 's') {//移进态时
                //录入符号栈
                vecChar.push_back(actionchar);
                //录入状态栈
                vecState.push_back(nextstate);
                //录入动作
                action += "移进";
            }
            else if (nextstaters == 'r') {//规约态时
                //获取规约句子和需要删除的字符个数
                string g = Grammars[nextstate].grammerSentence;
                int descount = g.length() - 3;//减去A->
                //测试代码
                /*cout<<g<<' '<< Syntaxline[vecSyntaxcount]<<endl;*/
                //保持字符不输入
                vecSyntaxcount--;
                //pop出去删除的字符
                for (int i = 0;i < descount;i++) {
                    vecChar.pop_back();
                }
                //pop出去删除的状态
                for (int i = 0;i < descount;i++) {
                    vecState.pop_back();
                }
                //加入规约后的字符
                vecChar.push_back(g[0]);
                //测试代码
                /*cout << "vecState.size():" << vecState.size() - 1 << ' ' << vecState[vecState.size() - 1] << endl;*/
                //录入状态栈
                int nextstatechange = Statesmp[vecState[vecState.size() - 1]][g[0]][0];
                //修改GOTOstatenum
                GOTOstatenum = nextstatechange;

                vecState.push_back(nextstatechange);
                //录入动作
                action += "规约: ";
                action += g;
            }

            //正常结束
            if (vecState[vecState.size() - 1] == 1) {
                finishanalysis = true;
            }

        }//如果没找到
        else if (Statesmp[vecState[vecState.size() - 1]][Syntaxline[vecSyntaxcount]].size() == 0) {
            
            //当前状态和当前录入的符号和上一个符号
            int nowstate = vecState[vecState.size() - 1];
            int nowalpha = Syntaxline[vecSyntaxcount];
            int beforealpha = Syntaxline[vecSyntaxcount - 1];
            
            finishanalysis = true;
            unprint = true;
        }
        
        //没有出现错误可以输出
        if (unprint == false) {
            //输出
            string vecCharoutput = "";//符号栈输出
            string vecStateoutput = "";//状态栈输出
            string vecSyntaxoutput = "";//输入符号串输出
            //符号栈输出
            for (int i = 0;i < vecChar.size();i++) {
                vecCharoutput += vecChar[i];
            }
            cout << left << setw(30) << vecCharoutput << "| ";
            Processfs << left << setw(30) << vecCharoutput << "| ";
            //状态栈输出
            for (int i = 0;i < vecState.size();i++) {
                vecStateoutput += to_string(vecState[i]);
                vecStateoutput += ' ';
            }
            cout << left << setw(65) << vecStateoutput << "| ";
            Processfs << left << setw(65) << vecStateoutput << "| ";
            //输入符号串输出
            for (int i = vecSyntaxcount + 1;i < Syntaxline.length();i++) {
                vecSyntaxoutput += Syntaxline[i];
            }
            cout << left << setw(55) << vecSyntaxoutput << "| ";
            Processfs << left << setw(55) << vecSyntaxoutput << "| ";
            //动作输出
            cout << left << setw(20) << action << "| ";
            Processfs << left << setw(20) << action << "| ";
            //输出记录ACTION和GOTO状态的符号
            cout << "  " << ACTIONstaters << left << setw(5) << ACTIONstate << "| ";
            Processfs << "  " << ACTIONstaters << left << setw(5) << ACTIONstate << "| ";
            if (GOTOstatenum != 0) {
                cout << " " << left << setw(5) << GOTOstatenum << "| ";
                Processfs << " " << left << setw(5) << GOTOstatenum << "| ";
            }
            else {
                cout << " " << left << setw(5) << ' ' << "| ";
                Processfs << " " << left << setw(5) << ' ' << "| ";
            }
            cout << endl;
            Processfs << endl;
        }
    }

    for (int i = 0;i < printcolnum;i++) {
        cout << '-';
        Processfs << '-';
    }
    cout << endl;
    Processfs << endl;
    if (unprint == true) {
        //输入录入字符检测缺少什么
        //检测字符为Syntaxline[vecSyntaxcount]
        string printstr = soveWrongPrompt(Syntaxline[vecSyntaxcount]);
        cout << "\033[31m" << "!!!!" << endl;
        cout << "语法错误，规约终止" << endl;
        cout << "错误原因如下：" << "\033[0m" << endl<<endl;
        cout << "错误行号为： " << LexicalProcess[vecSyntaxcount][2] <<endl;
        cout << "错误Token单词为： " << LexicalProcess[vecSyntaxcount][0] << endl;
        cout<<"类别为： " << LexicalProcess[vecSyntaxcount][1] << "\033[0m" << endl;
        cout<<endl << "\033[31m" << "可能是缺少： " << "\033[0m" << printstr << endl;

        Processfs << "\033[31m" << "!!!!" << endl;
        Processfs << "语法错误，规约终止" << endl;
        Processfs << "错误原因如下：" << "\033[0m" << endl << endl;
        Processfs << "错误行号为： " << LexicalProcess[vecSyntaxcount][2] << endl;
        Processfs << "错误Token单词为： " << LexicalProcess[vecSyntaxcount][0] << endl;
        Processfs << "类别为： " << LexicalProcess[vecSyntaxcount][1] << "\033[0m" << endl;
        Processfs << endl << "\033[31m" << "可能是缺少： " << "\033[0m" << printstr << endl;

        //终止
    }
    else {
        cout << "语法正确" << endl;
        Processfs << "语法正确" << endl;
    }
}

int main() {
    bool checkwrong = checkWrong();
    //测试代码
    //for (int i = 0;i < LexicalProcesslinecount;i++) {
    //    cout <<left<<setw(15)<< LexicalProcess[i][0] << left << setw(15) << LexicalProcess[i][1] << left << setw(15) << LexicalProcess[i][2] << endl;
    //}

    ////false 没有错误 ； true 有错误
    if (checkwrong == false) {
        getGrammar();

        showGrammar();

        FirstSetCreate();

        showFirstSet();

        IStatesCreate();

        showIStates();
        showACTIONGOTO();
  
        solve();
    }
    else {
        ofstream Processfs("SyntaxAnalysisProcess.txt");
        Processfs << "词法错误" << endl;
        cout << "词法错误" << endl;
        Processfs << "  token内容      类别          行号" << endl;
        cout << "  token内容      类别          行号" << endl;
        for (int i = 0;i < LexicalProcesslinecount;i++) {
            if (LexicalProcess[i][1].find("非法") != string::npos) {
                cout <<"  "  << left << setw(15) << LexicalProcess[i][0]  << "\033[31m" << left << setw(15) << LexicalProcess[i][1] << "\033[0m" << LexicalProcess[i][2] << endl;
                Processfs << "  " << left << setw(15) << LexicalProcess[i][0]  << left << setw(15) << LexicalProcess[i][1]  << LexicalProcess[i][2] << endl;
            }
        }
    }
    Processfs.close();
    return 0;
}