package com.njust.csp.window;

import com.njust.csp.POJO.ExamResults;
import com.njust.csp.service.CspService;
import com.njust.csp.uitls.FileUtils;
import lombok.SneakyThrows;
import org.apache.poi.hssf.usermodel.HSSFWorkbook;
import org.apache.poi.ss.usermodel.Workbook;
import org.apache.poi.xssf.usermodel.XSSFWorkbook;

import javax.swing.*;
import javax.swing.border.EtchedBorder;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.ItemEvent;
import java.awt.event.ItemListener;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.List;

//@Component
public class ExamFrame extends JFrame {
    JPanel container;
    JButton addNewExamResults;
    JTextField TimeTextArea;
    //    @Autowired
    CspService cspService;

    public ExamFrame(CspService cspService) {
        setTitle("导入考试成绩表单");
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setBounds(1000, 1000, 500, 360);
        setResizable(false);
        setLocationRelativeTo(null);
        this.cspService = cspService;
        container = new JPanel();
        this.setContentPane(container);
        container.setLayout(null);
        ImageIcon backimg;
        backimg = new ImageIcon("././././././././img/import.jpeg");
        //输入csp成绩的考试时间
       // TimeTextArea = new JTextField("请输入考试时间：如2022-9", 20); // 单行文本框
        //container.add(TimeTextArea);
        //输入CSP成绩的考试时间
        JLabel titleLabel = new JLabel("请输入考试年份：");
        titleLabel.setBorder(BorderFactory.createEtchedBorder(EtchedBorder.RAISED));
        //调节字体
        titleLabel.setFont(new Font("华文楷体", Font.BOLD, 20));
        titleLabel.setForeground(Color.BLACK);
        //调整标签位置
        titleLabel.setBounds(25, 50, 500, 50);
        titleLabel.setOpaque(false);
        //使标签上的文字居中
        titleLabel.setHorizontalAlignment(SwingConstants.CENTER);
        //将标签添加到容器中
        container.add(titleLabel);
        JComboBox<String> comboBox1 = new JComboBox<>();
        comboBox1.setEditable(false);
        comboBox1.addItem("2022");
        comboBox1.addItem("2021");
        comboBox1.addItem("2020");
        comboBox1.addItem("2019");
        comboBox1.addItem("2018");
        comboBox1.setFont(new Font("华文楷体",Font.BOLD,20));
        comboBox1.setBounds(550,50,100,50);
        container.add(comboBox1);
        comboBox1.addItemListener(new ItemListener() {
            @Override
            public void itemStateChanged(ItemEvent itemEvent) {
                String desc = String.format("您点击了第%d项，所选年份是%s",
                        comboBox1.getSelectedIndex(), comboBox1.getSelectedItem().toString());
                titleLabel.setText(desc);
            }
        });
        JLabel titleLabel2 = new JLabel("请输入考试月份：");
        titleLabel2.setBorder(BorderFactory.createEtchedBorder(EtchedBorder.RAISED));
        //调节字体
        titleLabel2.setFont(new Font("华文楷体", Font.BOLD, 20));
        titleLabel2.setForeground(Color.BLACK);
        //调整标签位置
        titleLabel2.setBounds(25, 125, 500, 50);
        titleLabel2.setOpaque(false);
        //使标签上的文字居中
        titleLabel2.setHorizontalAlignment(SwingConstants.CENTER);
        //将标签添加到容器中
        container.add(titleLabel2);
        JComboBox<String> comboBox = new JComboBox<>();
        comboBox.setEditable(false);
        comboBox.addItem("01");
        comboBox.addItem("02");
        comboBox.addItem("03");
        comboBox.addItem("04");
        comboBox.addItem("05");
        comboBox.addItem("06");
        comboBox.addItem("07");
        comboBox.addItem("08");
        comboBox.addItem("09");
        comboBox.addItem("10");
        comboBox.addItem("11");
        comboBox.addItem("12");
        comboBox.setFont(new Font("华文楷体",Font.BOLD,20));
        comboBox.setBounds(550,125,100,50);
        container.add(comboBox);
        comboBox.addItemListener(new ItemListener() {
            @Override
            public void itemStateChanged(ItemEvent itemEvent) {
                String test = String.format("您点了第%d项，所选月份是%s",

                        comboBox.getSelectedIndex(), comboBox.getSelectedItem().toString());
                titleLabel2.setText(test);
            }
        });
        //导入考试成绩按钮
        addNewExamResults = new JButton("导入考试成绩");
        addNewExamResults.setFont(new Font("华文楷体",Font.BOLD,20));
        container.add(addNewExamResults);
        addNewExamResults.addActionListener(new ActionListener() {
            @SneakyThrows
            @Override
            public void actionPerformed(ActionEvent e) {
                Workbook excelFile = readExcel(addNewExamResults);
                String Year = comboBox1.getSelectedItem().toString();
                String month = comboBox.getSelectedItem().toString();
                String s = Year + '-' + month;
                if (excelFile != null){
                    List<ExamResults> examResults = FileUtils.addNewExamResults(excelFile, s);
                    if(examResults != null) {
                        //导入成功提示框
                        JOptionPane.showMessageDialog(null, "数据库已更新", "success！", JOptionPane.INFORMATION_MESSAGE);
                        cspService.addNewExamResults(examResults);
                        cspService.updatePerfectStudentFree(FileUtils.PerfectExamResults(excelFile, s));
                    }
                }

            }
        });
        addNewExamResults.setForeground(Color.DARK_GRAY);
        addNewExamResults.setFont(new Font("华文楷体", Font.BOLD, 20));
        addNewExamResults.setBackground(Color.LIGHT_GRAY);
        addNewExamResults.setBounds(200, 215, 250, 40);
        container.add(addNewExamResults);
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
        this.setSize(700, 500);
        //设置窗体关闭方式
        this.setDefaultCloseOperation(WindowConstants.DISPOSE_ON_CLOSE);
        this.setVisible(true);
    }

    //获取文件
    public Workbook readExcel(JButton button) throws IOException {
        Workbook wk = null;
        JFileChooser chooser = new JFileChooser();             //设置选择器
        chooser.setMultiSelectionEnabled(false);             //设为单选
        int result1 = chooser.showOpenDialog(button);//打开文件选择框，并获取文件选择框点击的按钮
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
