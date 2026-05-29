package com.njust.csp.window;

import com.njust.csp.POJO.ExamResults;
import com.njust.csp.POJO.StudentInformation;
import com.njust.csp.service.CspService;

import javax.swing.*;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.List;

public class QueryResultsFrame extends JFrame{
    JPanel container;
    CspService cspService;
    JTable table;
    JLabel jLabel;
    JTextField average;
    String isPriority; //优先级那列是输出数字还是输出是否报名
    JFrame frame = this;

    public QueryResultsFrame(CspService cspService,Object results,String str){
        this.isPriority=str;
        this.cspService=cspService;
        container = new JPanel();
        this.setContentPane(container);
        if(results.getClass().equals(String.class)){
            {//字符串类型，说明没有查到结果
                jLabel = new JLabel((String) results);
                //使标签上的文字居中
                jLabel.setHorizontalAlignment(SwingConstants.CENTER);
                //将标签添加到容器中
                container.add(jLabel);
            }
        }else{
            String[] columnNames = null;
            //表示查询的对象为学生信息还是考试信息
            //1表示学生信息，2表示考试信息
            int target = 0;
            if(results.getClass().equals(ArrayList.class)){ //如果他是一个列表
                if(((ArrayList) results).get(0).getClass().equals(StudentInformation.class)){ //判断列表中的类型
                    // 定义表格数据数组
                    target = 1;
                    Object[][] tableValues = new Object[((ArrayList) results).size()][5];
                    for(int i=0;i<((ArrayList) results).size();i++){
                        StudentInformation stuInf=(StudentInformation)((ArrayList) results).get(i);
                        tableValues[i][0]=stuInf.getName();
                        tableValues[i][1]=stuInf.getNumber();
                        if(stuInf.isFreeChance()){
                            tableValues[i][2]="有";
                        }else{
                            tableValues[i][2]="无";
                        }
                        if(stuInf.getPriority()>0){
                            if(isPriority.equals("priority desc")){
                                tableValues[i][3]=stuInf.getPriority();
                            }else{
                                tableValues[i][3]="已报名";
                            }
                        }else{
                            tableValues[i][3]="未报名";
                        }
                        tableValues[i][4]=stuInf.getTimeOfAdmission();
                    }
                    columnNames = new String[]{"姓名", "学号", "免费机会", "是否报名", "入学时间"}; // 定义表格列名数组
                    if(isPriority.equals("priority desc")){
                        columnNames[3]="优先级";
                    }
                    // 创建指定列名和数据的表格
                    table = new JTable(tableValues, columnNames){
                        public boolean isCellEditable(int row, int column) {
                            return false;
                        }
                    };
                    // 创建显示表格的滚动面板
                    JScrollPane scrollPane = new JScrollPane(table);
                    // 将滚动面板添加到边界布局的中间
                    getContentPane().add(scrollPane, BorderLayout.CENTER);
                }else if(((ArrayList) results).get(0).getClass().equals(ExamResults.class)){ //结果是考试信息
                    target = 2;
                    // 定义表格数据数组
                    Object[][] tableValues = new Object[((ArrayList) results).size()][6];
                    for(int i=0;i<((ArrayList) results).size();i++){
                        ExamResults examResult=(ExamResults)((ArrayList) results).get(i);
                        tableValues[i][0]=examResult.getNumber();
                        tableValues[i][1]=examResult.getTotalCertificationScore();
                        tableValues[i][2]=examResult.getExaminationDate();
                        tableValues[i][3]=examResult.getThisRank();
                        tableValues[i][4]=examResult.getCompareRank();
                        tableValues[i][5]=examResult.getThisCertificationScore();
                    }
                    columnNames = new String[]{"学号", "认证总分", "考试时间", "本次排名(%)", "累计排名(%)", "认证成绩"}; // 定义表格列名数组
                    // 创建指定列名和数据的表格
                    table = new JTable(tableValues, columnNames){
                        public boolean isCellEditable(int row, int column) {
                            return false;
                        }
                    };
                    // 创建显示表格的滚动面板
                    JScrollPane scrollPane = new JScrollPane(table);
                    // 将滚动面板添加到边界布局的中间
                    getContentPane().add(scrollPane, BorderLayout.CENTER);
                }
            }else{
                //查询结果不为字符串，说明为单条信息
                if(results.getClass().equals(StudentInformation.class)){
                    target = 1;
                    Object[][] tableValues = new Object[1][5];
                    tableValues[0][0]=((StudentInformation) results).getName();
                    tableValues[0][1]=((StudentInformation) results).getNumber();
                    if(((StudentInformation) results).isFreeChance()){
                        tableValues[0][2]="有";
                    }else{
                        tableValues[0][2]="无";
                    }
                    if(((StudentInformation) results).getPriority()>0){
                        if(isPriority.equals("priority desc")){
                            tableValues[0][3]=((StudentInformation) results).getPriority();
                        }else{
                            tableValues[0][3]="已报名";
                        }
                    }else{
                        tableValues[0][3]="未报名";
                    }
                    tableValues[0][4]=((StudentInformation) results).getTimeOfAdmission();
                    columnNames = new String[]{"姓名", "学号", "免费机会", "是否报名", "入学时间"}; // 定义表格列名数组
                    if(isPriority.equals("priority desc")){
                        columnNames[3]="优先级";
                    }
                    // 创建指定列名和数据的表格
                    table = new JTable(tableValues, columnNames){
                        public boolean isCellEditable(int row, int column) {
                            return false;
                        }
                    };
                    // 创建显示表格的滚动面板
                    JScrollPane scrollPane = new JScrollPane(table);
                    // 将滚动面板添加到边界布局的中间
                    getContentPane().add(scrollPane, BorderLayout.CENTER);
                }else if(results.getClass().equals(ExamResults.class)){ //返回的是考试信息
                    target = 2;
                    Object[][] tableValues = new Object[1][6];
                    tableValues[0][0]=((ExamResults) results).getNumber();
                    tableValues[0][1]=((ExamResults) results).getTotalCertificationScore();
                    tableValues[0][2]=((ExamResults) results).getExaminationDate();
                    tableValues[0][3]=((ExamResults) results).getThisRank();
                    tableValues[0][4]=((ExamResults) results).getCompareRank();
                    tableValues[0][5]=((ExamResults) results).getThisCertificationScore();
                    columnNames = new String[]{"学号", "认证总分", "考试时间", "本次排名", "累计排名", "认证成绩"}; // 定义表格列名数组
                    // 创建指定列名和数据的表格
                    table = new JTable(tableValues, columnNames){
                        public boolean isCellEditable(int row, int column) {
                            return false;
                        }
                    };
                    // 创建显示表格的滚动面板
                    JScrollPane scrollPane = new JScrollPane(table);
                    // 将滚动面板添加到边界布局的中间
                    getContentPane().add(scrollPane, BorderLayout.CENTER);
                }
            }

            final String[] columnString = columnNames;
            JButton change = new JButton("修改选中的行");
            int finalTarget1 = target;
            change.addActionListener(new ActionListener() {
                @Override
                public void actionPerformed(ActionEvent e) {
                    int row = table.getSelectedRow();
                    if(row == -1){
                        JOptionPane.showMessageDialog(frame, "未选中任何行", "未选中任何行" , JOptionPane.WARNING_MESSAGE);
                    }else {
                        //从表格中获取表头与需要更新的数据
                        int len = columnString.length;
                        String[] value = new String[len];
                        for (int i = 0; i < len; i++) {
                            value[i] = table.getValueAt(row, i).toString();
                        }
                        //新建信息更新窗口
                        ChangeFrame changeFrame = new ChangeFrame(frame, cspService, columnString, value, finalTarget1);
                        changeFrame.setTitle("修改信息");

                    }
                }
            });
            container.add(change);

            JButton create = new JButton("新增单条信息");
            int finalTarget = target;
            create.addActionListener(new ActionListener() {
                @Override
                public void actionPerformed(ActionEvent e) {
                    //新建信息更新窗口
                    ChangeFrame changeFrame = new ChangeFrame(frame, cspService, columnString, finalTarget);
                    changeFrame.setTitle("新增信息");
                }
            });
            container.add(create);

            JButton delete = new JButton("删除选中信息");
            int finalTarget2 = target;
            delete.addActionListener(new ActionListener() {
                @Override
                public void actionPerformed(ActionEvent e) {
                    int row = table.getSelectedRow();
                    if(row == -1){
                        JOptionPane.showMessageDialog(frame, "未选中任何行", "未选中任何行" , JOptionPane.WARNING_MESSAGE);
                    }else{
                        int len = columnString.length;
                        if(finalTarget2 == 1){
                            StudentInformation student = new StudentInformation();
                            for(int i = 0; i < len;i ++){
                                String tmp = (String) table.getValueAt(row,i);
                                if(columnString[i].equals("姓名")){
                                    student.setName(tmp);
                                }
                                if(columnString[i].equals("学号")){
                                    student.setNumber(tmp);
                                }
                                if(columnString[i].equals("免费机会")){
                                    student.setFreeChance(tmp.equals("有"));
                                }
                                if(columnString[i].equals("是否报名")){
                                    if(tmp.equals("是"))
                                        student.setPriority(1);
                                    else
                                        student.setPriority(-1);
                                }
                                if(columnString[i].equals("入学时间")){
                                    student.setTimeOfAdmission(tmp);
                                }
                            }
                            cspService.delStudent(student);
                        }else{
                            ExamResults examResults = new ExamResults();
                            for(int i = 0; i < len;i ++){
                                String tmp = table.getValueAt(row,i).toString();
                                if(columnString[i].equals("学号")){
                                    examResults.setNumber(tmp);
                                }
                                if(columnString[i].equals("认证总分")){
                                    examResults.setTotalCertificationScore(Integer.parseInt(tmp));
                                }
                                if(columnString[i].equals("考试时间")){
                                    examResults.setExaminationDate(tmp);
                                }
                                if(columnString[i].equals("本次排名(%)")){
                                    examResults.setThisRank(Double.parseDouble(tmp));
                                }
                                if(columnString[i].equals("累计排名(%)")){
                                    examResults.setCompareRank(Double.parseDouble(tmp));
                                }
                                if(columnString[i].equals("认证成绩")){
                                    examResults.setThisCertificationScore(Integer.parseInt(tmp));
                                }
                            }
                            cspService.delExamResult(examResults);
                        }
                        JOptionPane.showMessageDialog(frame, "修改已完成，请重新查询查看", "修改成功" , JOptionPane.INFORMATION_MESSAGE);
                        frame.dispose();
                    }
                }
            });
            container.add(delete);
        }
    }

    public void showAverage(List<ExamResults> results){
        int sum=0;
        for(int i=0;i<results.size();i++){
            ExamResults examResults=results.get(i);
            sum+=examResults.getThisCertificationScore();
        }
        average=new JTextField("认证成绩平均分："+sum/results.size());
        container.add(average);
    }

    //设置窗体样式
    public void setStyle(){
        //设置容器的背景颜色
        container.setBackground(Color.white);
        //设置窗体大小
        this.setSize(550, 600);
        //设置窗体关闭方式
        this.setDefaultCloseOperation(WindowConstants.DISPOSE_ON_CLOSE);
        this.setVisible(true);
    }
}
