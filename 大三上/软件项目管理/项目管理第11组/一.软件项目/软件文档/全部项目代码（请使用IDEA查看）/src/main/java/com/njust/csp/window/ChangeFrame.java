package com.njust.csp.window;

import com.njust.csp.POJO.ExamResults;
import com.njust.csp.POJO.StudentInformation;
import com.njust.csp.service.CspService;

import javax.swing.*;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class ChangeFrame extends JFrame {
    JFrame frame = this;
    JFrame lastFrame;
    JPanel container;
    String[] columnNames;
    String[] value;
    List<JLabel> labels = new ArrayList<>();
    List<JTextField> textFields = new ArrayList<>();
    Map<JTextField,String> jTextFieldStringMap = new HashMap<>();
    CspService cspService;
    int action,target;

    ChangeFrame(JFrame lastFrame,CspService cspService, String[] columnNames, String[] value, int target){
        this.lastFrame = lastFrame;
        this.cspService = cspService;
        this.columnNames = columnNames;
        this.value = value;
        this.action = 1;
        this.target = target;
        isShow();
    }

    ChangeFrame(JFrame lastFrame, CspService cspService, String[] columnNames, int target){
        this.lastFrame = lastFrame;
        this.cspService = cspService;
        this.columnNames = columnNames;
        int len = columnNames.length;
        value = new String[len];
        for(int i = 0; i < len;i ++){
            value[i] = "";
        }
        this.action = 2;
        this.target = target;
        isShow();
    }

    void isShow(){
        int len = columnNames.length;
        this.setSize(400,500);
        container = new JPanel(new GridLayout(len+1,2,20,10));
        this.setContentPane(container);
        for(int i = 0; i < len;i ++) {
            JLabel label = new JLabel(columnNames[i]);
            labels.add(label);

            JTextField textField = new JTextField(value[i]);
            jTextFieldStringMap.put(textField, columnNames[i]);
            if(action == 1&&(columnNames[i].equals("学号")||columnNames[i].equals("考试时间"))){
                textField.setEditable(false);
            }
            textFields.add(textField);
        }
        for(int i = 0; i < len;i ++) {
            container.add(labels.get(i));
            container.add(textFields.get(i));
        }

        JButton update = new JButton("确认");
        update.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                //此处要写数据库交互
                //action为1表示更新，为2表示新增
                if(target == 1){
                    StudentInformation student = new StudentInformation();
                    for(int i = 0; i < len;i ++){
                        JLabel label = labels.get(i);
                        JTextField textField = textFields.get(i);
                        if(textField.getText().equals("")){
                            JOptionPane.showMessageDialog(frame, "输入项不能为空", "修改失败" , JOptionPane.WARNING_MESSAGE);
                            return;
                        }
                        if(jTextFieldStringMap.get(textField).equals("姓名")){
                            student.setName(textField.getText());
                        }
                        if(jTextFieldStringMap.get(textField).equals("学号")){
                            student.setNumber(textField.getText());
                        }
                        if(jTextFieldStringMap.get(textField).equals("免费机会")){
                            student.setFreeChance(textField.getText().equals("有"));
                        }
                        if(jTextFieldStringMap.get(textField).equals("是否报名")){
                            if(textField.getText().equals("是"))
                                student.setPriority(1);
                            else
                                student.setPriority(-1);
                        }
                        if(jTextFieldStringMap.get(textField).equals("入学时间")){
                            student.setTimeOfAdmission(textField.getText());
                        }
                    }
                    if(action == 1){
                        cspService.updateStudent(student);
                    }else{
                        StudentInformation studentInformation = cspService.getStudentByNumber(student.getNumber());
                        if(studentInformation != null){
                            JOptionPane.showMessageDialog(frame, "学号已存在，请勿重复添加", "修改失败" , JOptionPane.WARNING_MESSAGE);
                            return;
                        }
                        cspService.addStudent(student);
                    }
                }else{
                    ExamResults examResults = new ExamResults();
                    for(int i = 0; i < len;i ++){
                        JLabel label = labels.get(i);
                        JTextField textField = textFields.get(i);
                        if(textField.getText().equals("")){
                            JOptionPane.showMessageDialog(frame, "输入项不能为空", "修改失败" , JOptionPane.WARNING_MESSAGE);
                            return;
                        }
                        if(jTextFieldStringMap.get(textField).equals("学号")){
                            examResults.setNumber(textField.getText());
                        }
                        if(jTextFieldStringMap.get(textField).equals("认证总分")){
                            examResults.setTotalCertificationScore(Integer.parseInt(textField.getText()));
                        }
                        if(jTextFieldStringMap.get(textField).equals("考试时间")){
                            examResults.setExaminationDate(textField.getText());
                        }
                        if(jTextFieldStringMap.get(textField).equals("本次排名(%)")){
                            examResults.setThisRank(Double.parseDouble(textField.getText()));
                        }
                        if(jTextFieldStringMap.get(textField).equals("累计排名(%)")){
                            examResults.setCompareRank(Double.parseDouble(textField.getText()));
                        }
                        if(jTextFieldStringMap.get(textField).equals("认证成绩")){
                            examResults.setThisCertificationScore(Integer.parseInt(textField.getText()));
                        }
                    }
                    if(action == 1){
                        cspService.updateExamResult(examResults);
                    }else{
                        ExamResults examResults1 = cspService.getExamResultByNumberAndDate(examResults.getNumber(),examResults.getExaminationDate());
                        if(examResults1 != null){
                            JOptionPane.showMessageDialog(frame, "考试记录已存在，请勿重复添加", "修改失败" , JOptionPane.WARNING_MESSAGE);
                            return;
                        }
                        cspService.addExamResult(examResults);
                    }
                }

                JOptionPane.showMessageDialog(frame, "修改已完成，请重新查询查看", "修改成功" , JOptionPane.INFORMATION_MESSAGE);
                frame.dispose();
                lastFrame.dispose();
            }
        });
        container.add(update);

        JButton cancel = new JButton("取消");
        cancel.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                frame.dispose();
            }
        });
        container.add(cancel);

        this.setDefaultCloseOperation(WindowConstants.DISPOSE_ON_CLOSE);
        this.setVisible(true);
    }
}
