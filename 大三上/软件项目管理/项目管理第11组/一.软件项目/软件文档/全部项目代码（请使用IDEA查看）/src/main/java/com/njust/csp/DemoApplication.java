package com.njust.csp;

import org.mybatis.spring.annotation.MapperScan;
import org.springframework.boot.autoconfigure.SpringBootApplication;
import org.springframework.boot.builder.SpringApplicationBuilder;
import org.springframework.context.ConfigurableApplicationContext;

import javax.swing.UIManager;
import javax.swing.UnsupportedLookAndFeelException;

@MapperScan("com.njust.csp.mapper")
@SpringBootApplication
public class DemoApplication {

    public static void main(String[] args) {
        //界面格式
        try {
            UIManager.setLookAndFeel(UIManager.getSystemLookAndFeelClassName());
        } catch (ClassNotFoundException | InstantiationException | IllegalAccessException
                 | UnsupportedLookAndFeelException e) {
            // TODO Auto-generated catch block
            e.printStackTrace();
        }
//        ConfigurableApplicationContext run = SpringApplication.run(DemoApplication.class, args);
        ConfigurableApplicationContext run = new SpringApplicationBuilder(DemoApplication.class).headless(false).run(args);
//        FileUtils.exportExcel(null,"excel1.xlsx");
    }

}
