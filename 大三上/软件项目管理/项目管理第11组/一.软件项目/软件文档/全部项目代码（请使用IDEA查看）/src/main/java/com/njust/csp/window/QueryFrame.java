package com.njust.csp.window;

import com.njust.csp.POJO.ExamResults;
import com.njust.csp.POJO.StudentInformation;
import com.njust.csp.service.CspService;

import javax.swing.*;
import javax.swing.border.EtchedBorder;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.List;

//@Component
public class QueryFrame extends JFrame {
    JPanel container;
    //查询学生信息的按钮
    JButton selectStudentFromNumber,selectStudentOrderByNumber,selectStudentOrderByName,selectStudentOrderByTime,selectStudentHaveFreeChance,selectStudentNoFreeChance,selectStudentByPriority;
    //查询考试信息的按钮
    JButton selectExamFromNumber,selectExamFromDate,selectExamFromNumberAndDate,selectaExamOrderByNumber,selectExamOrderByTotalScore,selectExamOrderByCompareRank,selectExamFromDateOrderByThisRank,selectExamFromDateOrderByThisScore;
    JTextField numberTextArea,nameTextArea,numberTextAreaForExam,dateTextAreaForExam;
    QueryResultsFrame queryResultsFrame; //显示查询结果的窗口
//    @Autowired
    CspService cspService;
    public QueryFrame(CspService cspService) {
        setTitle("CSP报名辅助系统_查询页面");
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setBounds(1000, 1000, 500, 360);
        setResizable(false);
        setLocationRelativeTo(null);
        this.cspService = cspService;
        container = new JPanel();
        container.setBorder(BorderFactory.createLoweredBevelBorder());
        this.setContentPane(container);
        container.setLayout(null);
        ImageIcon backimg;
        backimg = new ImageIcon("././././././././img/query .jpeg");
        JLabel titleLabel1 = new JLabel("查询学生信息");
        titleLabel1.setBorder(BorderFactory.createEtchedBorder(EtchedBorder.RAISED));
        //调节字体
        titleLabel1.setFont(new Font("华文楷体", Font.BOLD, 30));
        titleLabel1.setForeground(Color.RED);
        //调整标签位置
        titleLabel1.setBounds(175, 25, 300, 50);
        titleLabel1.setOpaque(false);
        //使标签上的文字居中
        titleLabel1.setHorizontalAlignment(SwingConstants.CENTER);
        //将标签添加到容器中
        container.add(titleLabel1);
        JLabel titleLabel = new JLabel("查询考试信息");
        titleLabel.setBorder(BorderFactory.createEtchedBorder(EtchedBorder.RAISED));
        //调节字体
        titleLabel.setFont(new Font("华文楷体", Font.BOLD, 30));
        titleLabel.setForeground(Color.RED);
        //调整标签位置
        titleLabel.setBounds(175, 390, 300, 50);
        titleLabel.setOpaque(false);
        //使标签上的文字居中
        titleLabel.setHorizontalAlignment(SwingConstants.CENTER);
        //将标签添加到容器中
        container.add(titleLabel);
        //两个数据库全部信息 按学号查询信息/考试记录 查询某一次考试信息（额外显示最高分及其学号，平均分）
        //根据学号或姓名查询学生信息
        numberTextArea = new JTextField("请输入学号",15); // 单行文本框
        container.add(numberTextArea);
        numberTextArea.setFont(new Font("华文楷体",Font.BOLD,20));
        numberTextArea.setBounds(25,100,300,50);
        numberTextArea.setBorder(BorderFactory.createLoweredBevelBorder());
        nameTextArea = new JTextField("请输入姓名",15); // 单行文本框
        container.add(nameTextArea);
        nameTextArea.setFont(new Font("华文楷体",Font.BOLD,20));
        nameTextArea.setBounds(350,100,300,50);
        nameTextArea.setBorder(BorderFactory.createLoweredBevelBorder());
        selectStudentFromNumber = new JButton("根据学号或姓名查询学生信息");
        selectStudentFromNumber.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentFromNumber.setBounds(350,175,300,50);
        container.add(selectStudentFromNumber);
        selectStudentFromNumber.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String number = numberTextArea.getText();
                String name=nameTextArea.getText();
                StudentInformation results;
                if(number.equals("请输入学号")) {
                    results = cspService.getStudentByName(name);
                }else{
                    results = cspService.getStudentByNumber(number);
                }
                if(results!=null){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle(results.getNumber() + "的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有该学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据学号排序输出学生信息
        selectStudentOrderByNumber=new JButton("按学号排序输出学生信息");
        container.add(selectStudentOrderByNumber);
        selectStudentOrderByNumber.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentOrderByNumber.setBounds(25,175,300,50);
        selectStudentOrderByNumber.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "number";
                List<StudentInformation> results=cspService.getStudentOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("按学号排序的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据姓名排序输出学生信息
        selectStudentOrderByName=new JButton("按姓名排序输出学生信息");
        selectStudentOrderByName.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentOrderByName.setBounds(375,550,300,50);
        //container.add(selectStudentOrderByName);
        selectStudentOrderByName.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "name";
                List<StudentInformation> results=cspService.getStudentOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("按姓名排序的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据时间排序输出学生信息
        selectStudentOrderByTime=new JButton("按年级排序输出学生信息");
        selectStudentOrderByTime.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentOrderByTime.setBounds(350,250,300,50);
        container.add(selectStudentOrderByTime);
        selectStudentOrderByTime.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "time_of_admission";
                List<StudentInformation> results=cspService.getStudentOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("按时间排序的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //按优先级排序输出学生
        selectStudentByPriority=new JButton("按优先级排序输出学生");
        selectStudentByPriority.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentByPriority.setBounds(25,250,300,50);
        container.add(selectStudentByPriority);
        selectStudentByPriority.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "priority desc";
                List<StudentInformation> results=cspService.getStudentOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,str);
                    queryResultsFrame.setTitle("按学号排序的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //查询有免费机会的学生
        selectStudentHaveFreeChance=new JButton("查询有免费机会的学生");
        selectStudentHaveFreeChance.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentHaveFreeChance.setBounds(25,325,300,50);
        container.add(selectStudentHaveFreeChance);
        selectStudentHaveFreeChance.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                int freeChance = 1;
                List<StudentInformation> results=cspService.getStudentByFreeChance(freeChance);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("有免费机会的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //查询没有免费机会的学生
        selectStudentNoFreeChance=new JButton("查询没有免费机会的学生");
        selectStudentNoFreeChance.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectStudentNoFreeChance.setBounds(350,325,300,50);
        container.add(selectStudentNoFreeChance);
        selectStudentNoFreeChance.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                int freeChance = 0;
                List<StudentInformation> results=cspService.getStudentByFreeChance(freeChance);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("无免费机会的学生信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有学生信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        numberTextAreaForExam=new JTextField("请输入学号",10);
        numberTextAreaForExam.setFont(new Font("华文楷体",Font.BOLD,20));
        numberTextAreaForExam.setBounds(25,475,300,50);
        numberTextAreaForExam.setBorder(BorderFactory.createLoweredBevelBorder());
        container.add(numberTextAreaForExam);
        dateTextAreaForExam=new JTextField("请输入考试时间",10);
        dateTextAreaForExam.setFont(new Font("华文楷体",Font.BOLD,20));
        dateTextAreaForExam.setBounds(350,475,300,50);
        dateTextAreaForExam.setBorder(BorderFactory.createLoweredBevelBorder());
        container.add(dateTextAreaForExam);
        //根据学号查询考试信息
        selectExamFromNumber = new JButton("根据学号查询考试信息");
        selectExamFromNumber.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamFromNumber.setBounds(25,550,300,50);
        container.add(selectExamFromNumber);
        selectExamFromNumber.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String number = numberTextAreaForExam.getText();
                List<ExamResults> results=cspService.getExamResultByNumber(number);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle(number + "的考试信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有该学生的考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据考试时间查询考试信息
        selectExamFromDate = new JButton("根据考试时间查询考试信息");
        selectExamFromDate.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamFromDate.setBounds(350,550,300,50);
        container.add(selectExamFromDate);
        selectExamFromDate.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String date = dateTextAreaForExam.getText();
                List<ExamResults> results=cspService.getExamResultByDate(date);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle(date + "年的考试信息");
                    queryResultsFrame.showAverage(results);
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有该时间的考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据学号和考试时间查询考试信息
        selectExamFromNumberAndDate = new JButton("根据学号和考试时间查询");
        selectExamFromNumberAndDate.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamFromNumberAndDate.setBounds(25,625,300,50);
        container.add(selectExamFromNumberAndDate);
        selectExamFromNumberAndDate.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String number = numberTextAreaForExam.getText();
                String date= dateTextAreaForExam.getText();
                ExamResults results=cspService.getExamResultByNumberAndDate(number,date);
                if(results!=null){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle(number + "在"+ date + "年的考试信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有该学生该时间的考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据本次排名排序输出该时间的考试信息
        selectExamFromDateOrderByThisRank = new JButton("根据单次排名排序输出");
        selectExamFromDateOrderByThisRank.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamFromDateOrderByThisRank.setBounds(350,625,300,50);
        container.add(selectExamFromDateOrderByThisRank);
        selectExamFromDateOrderByThisRank.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String date= dateTextAreaForExam.getText();
                String str="this_rank";
                List<ExamResults> results=cspService.getExamResultByDateOrderByString(date,str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("根据单次排名排序的"+date+"的考试信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有该时间的考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据(本次)认证成绩排序输出该时间的考试信息 高到低
        selectExamFromDateOrderByThisScore = new JButton("根据认证成绩排序输出");
        selectExamFromDateOrderByThisScore.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamFromDateOrderByThisScore.setBounds(25,700,300,50);
        container.add(selectExamFromDateOrderByThisScore);
        selectExamFromDateOrderByThisScore.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String date= dateTextAreaForExam.getText();
                String str="this_certification_score desc";
                List<ExamResults> results=cspService.getExamResultByDateOrderByString(date,str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("根据认证成绩排序的的考试信息");
                    queryResultsFrame.showAverage(results);
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有该学生该时间的考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //根据学号排序输出考试信息
        selectaExamOrderByNumber= new JButton("按学号排序输出考试信息");
        selectaExamOrderByNumber.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectaExamOrderByNumber.setBounds(350,700,300,50);
        container.add(selectaExamOrderByNumber);
        selectaExamOrderByNumber.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "number";
                List<ExamResults> results=cspService.getExamResultOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("根据学号排序的的考试信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //按认证总分排序输出考试信息
        selectExamOrderByTotalScore= new JButton("按认证总分排序输出考试信息");
        selectExamOrderByTotalScore.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamOrderByTotalScore.setBounds(25,775,300,50);
        container.add(selectExamOrderByTotalScore);
        selectExamOrderByTotalScore.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "total_certification_score desc";
                List<ExamResults> results=cspService.getExamResultOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("根据认证总分排序的的考试信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //按累计排名排序输出考试信息
        selectExamOrderByCompareRank= new JButton("按累计排名排序输出考试信息");
        selectExamOrderByCompareRank.setFont(new Font("华文楷体",Font.PLAIN,20));
        selectExamOrderByCompareRank.setBounds(350,775,300,50);
        container.add(selectExamOrderByCompareRank);
        selectExamOrderByCompareRank.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                String str = "compare_rank";
                List<ExamResults> results=cspService.getExamResultOrderByString(str);
                if(results.size() != 0){
                    queryResultsFrame=new QueryResultsFrame(cspService,results,"");
                    queryResultsFrame.setTitle("根据累计排名排序的的考试信息");
                    queryResultsFrame.setStyle();
                }else{
                    String str1="没有考试信息";
                    queryResultsFrame=new QueryResultsFrame(cspService,str1,"");
                    queryResultsFrame.setStyle();
                }
            }
        });
        //        完成背景设置
        JLabel BackgroundLabel = new JLabel(backimg);
        BackgroundLabel.setBounds(0, 10, 700, 900);
        container.add(BackgroundLabel);
    }
    //设置窗体样式
    public void setStyle(){
        //设置容器的背景颜色
        container.setBackground(Color.white);
        //设置窗体大小
        this.setSize(700, 900);
        //设置窗体关闭方式
        this.setDefaultCloseOperation(WindowConstants.DISPOSE_ON_CLOSE);
        this.setVisible(true);
    }
}
