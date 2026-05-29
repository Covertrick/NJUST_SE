package com.njust.csp.window;

import com.njust.csp.TO.NewStudent;
import com.njust.csp.TO.Officialinform;
import com.njust.csp.TO.PreExcelStudent;
import com.njust.csp.service.CspService;
import com.njust.csp.uitls.FileUtils;
import lombok.SneakyThrows;
import org.apache.poi.hssf.usermodel.HSSFWorkbook;
import org.apache.poi.ss.usermodel.Workbook;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Component;

import javax.swing.*;
import javax.swing.border.EtchedBorder;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.List;

@Component
public class MyFrame extends JFrame { //运行出来的窗口
    JPanel container;
    JButton addPreExcel, addNewStudent, addOfficialInform, addNewExamResults, query;
    QueryFrame queryFrame;
    ExamFrame examFrame;
    @Autowired
    CspService cspService;

    public MyFrame() {
        setTitle("CSP报名辅助系统");
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setBounds(1000, 1000, 500, 360);
        setResizable(false);
        setLocationRelativeTo(null);

        container = new JPanel();
        container.setBorder(BorderFactory.createLoweredBevelBorder());
        this.setContentPane(container);
        container.setLayout(null);
//        //添加一个图片格式
        ImageIcon backimg;
        backimg = new ImageIcon("././././././././img/back.jpg");
        //调整次标题的格式
        JLabel titleLabel = new JLabel("CSP报名辅助系统");
        titleLabel.setBorder(BorderFactory.createEtchedBorder(EtchedBorder.RAISED));
        //调节字体
        titleLabel.setFont(new Font("华文楷体", Font.BOLD, 32));
        titleLabel.setForeground(Color.RED);
        //调整标签位置
        titleLabel.setBounds(175, 50, 300, 50);
        titleLabel.setOpaque(false);
        //使标签上的文字居中
        titleLabel.setHorizontalAlignment(SwingConstants.CENTER);
        //将标签添加到容器中
        container.add(titleLabel);
        //导入预报名按钮
        addPreExcel = new JButton("导入预报名excel文件");
        addPreExcel.addActionListener(new ActionListener() {
            @SneakyThrows
            @Override
            public void actionPerformed(ActionEvent e) {

                //点击触发
                Workbook excelFile = readExcel(addPreExcel);
                if (excelFile != null) {
                    List<PreExcelStudent> preExcelStudents = FileUtils.loadPreExcel(excelFile);
                    if (preExcelStudents!=null) {
                        //导入成功提示框
                        JOptionPane.showMessageDialog(null, "处理结果已成功导入至\r\n" + "C:\\CSPEXCEL", "success！", JOptionPane.INFORMATION_MESSAGE);
                        cspService.handlePreExcel(preExcelStudents);
                    }

//                    System.err.println(FileUtils.loadPreExcel(excelFile).toString());
                }
            }
        });
        addPreExcel.setForeground(Color.DARK_GRAY);
        addPreExcel.setFont(new Font("华文楷体", Font.BOLD, 20));
        addPreExcel.setBackground(Color.WHITE);
        addPreExcel.setBounds(200, 125, 250, 40);
        container.add(addPreExcel);
        //导入学生信息按钮
        addNewStudent = new JButton("导入学生名单");
        container.add(addNewStudent);
        addNewStudent.addActionListener(new ActionListener() {
            @SneakyThrows
            @Override
            public void actionPerformed(ActionEvent e) {
                Workbook excelFile = readExcel(addNewStudent);
                if (excelFile != null) {
                    List<NewStudent> newStudents = FileUtils.loadNewStudent(excelFile);
                    //导入成功提示框
                    if (newStudents!=null) {
                        JOptionPane.showMessageDialog(null, "数据库更新完成", "success！", JOptionPane.INFORMATION_MESSAGE);
                        cspService.addNewStudent(newStudents);
                    }
                }
            }
        });
        addNewStudent.setForeground(Color.DARK_GRAY);
        addNewStudent.setFont(new Font("华文楷体", Font.BOLD, 20));
        addNewStudent.setBackground(Color.WHITE);
        addNewStudent.setBounds(200, 190, 250, 40);
        container.add(addNewStudent);
        //导入官网报名信息
        addOfficialInform = new JButton("导入官网报名信息");
        container.add(addOfficialInform);
        addOfficialInform.addActionListener(new ActionListener() {
            @SneakyThrows
            @Override
            public void actionPerformed(ActionEvent e) {
                Workbook excelFile = readExcel(addOfficialInform);
                if (excelFile != null) {
                    List<Officialinform> officialinforms = FileUtils.loadOfficialInform(excelFile);
                    if (officialinforms != null) {
                        //导入成功提示框
                        JOptionPane.showMessageDialog(null, "数据库更新完成", "success！", JOptionPane.INFORMATION_MESSAGE);
                        cspService.handleOffcialInform(officialinforms);
                    }
                }
            }
        });
        addOfficialInform.setForeground(Color.DARK_GRAY);
        addOfficialInform.setFont(new Font("华文楷体", Font.BOLD, 20));
        addOfficialInform.setBackground(Color.WHITE);
        addOfficialInform.setBounds(200, 255, 250, 40);
        container.add(addOfficialInform);

        //导入或更新exam信息
        addNewExamResults = new JButton("导入考试成绩表单");
        container.add(addNewExamResults);
        addNewExamResults.addActionListener(new ActionListener() {
            @SneakyThrows
            @Override
            public void actionPerformed(ActionEvent e) {
                System.out.println("考试成绩");
                examFrame = new ExamFrame(cspService);
                examFrame.setStyle();
            }
        });
        addNewExamResults.setForeground(Color.DARK_GRAY);
        addNewExamResults.setFont(new Font("华文楷体", Font.BOLD, 20));
        addNewExamResults.setBackground(Color.WHITE);
        addNewExamResults.setBounds(200, 325, 250, 40);
        container.add(addNewExamResults);


        //查询功能
        query = new JButton("查询");
        container.add(query);
        query.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent e) {
                queryFrame = new QueryFrame(cspService);
                queryFrame.setStyle();
            }
        });
        query.setForeground(Color.BLACK);
        query.setFont(new Font("华文楷体", Font.BOLD, 20));
        query.setBackground(Color.WHITE);
        query.setBounds(200, 395, 250, 40);
        container.add(query);
        setStyle();
//        完成背景设置
        JLabel BackgroundLabel = new JLabel(backimg);
        BackgroundLabel.setBounds(0, 10, 700, 500);
        container.add(BackgroundLabel);
    }

    //设置窗体样式
    public void setStyle() {
        //设置容器的背景颜色
        container.setBackground(Color.white);
        //设置窗体大小
        this.setSize(700,500);
        //设置窗体关闭方式
        this.setDefaultCloseOperation(WindowConstants.EXIT_ON_CLOSE);
        this.setVisible(true);
    }

    //获取文件
    public Workbook readExcel(JButton button) throws IOException {
        Workbook wk = null;
        JFileChooser chooser = new JFileChooser();             //设置选择器
        chooser.setMultiSelectionEnabled(false);             //设为单选
        int result1 = chooser.showOpenDialog(button);     //打开文件选择框，并获取文件选择框点击的按钮
        File file = chooser.getSelectedFile();      //获取选择的文件
        if (file == null) {
            return wk;
        }
        String filepath = file.getAbsolutePath();      //获取绝对路径
        String fileType = filepath.substring(filepath.lastIndexOf('.') + 1); //获取文件类型

        //文件选择框“打开”
        if (result1 == JFileChooser.APPROVE_OPTION)
        {
            //获取选中文件的文件名
            String filename = chooser.getSelectedFile().getName();
            //获取二次确认框的按钮
            int result2 = JOptionPane.showConfirmDialog(null, "是否确定选中\r\n"+filename+"？\r\n选中后不可更改", "再次确认", JOptionPane.OK_CANCEL_OPTION);

            //二次确认框选择”确定“
            if (result2 == JOptionPane.OK_OPTION) {
                //不是xlsx文件就重选
                if (!fileType.equalsIgnoreCase("xlsx") && !fileType.equalsIgnoreCase("xls")) {
                    //文件格式错误提示弹窗
                    JOptionPane.showMessageDialog(null, "选中文件格式错误", "error！", JOptionPane.ERROR_MESSAGE);
                    wk = readExcel(button);
                }
                //获取输入流
                FileInputStream input = new FileInputStream(file);
                //是xlsx就返回XSSFWorkbook
                if (fileType.equalsIgnoreCase("xlsx")) {
                    return new XSSFWorkbook(input);
                }
                //是xls就返回HSSFWorkbook
                if (fileType.equalsIgnoreCase("xls")) {
                    return new HSSFWorkbook(input);
                }
                return wk;
            }


            //二次确认框选择”取消“，返回文件选择框
            else if (result2 == JOptionPane.CANCEL_OPTION)
            {
                wk = readExcel(button);
                return wk;
            }


            //二次确认框关闭弹窗，返回文件选择框
            else
            {
                wk = readExcel(button);
                return wk;
            }
        }

        //文件选择框“取消”或关闭窗口
        return null;
    }

}
