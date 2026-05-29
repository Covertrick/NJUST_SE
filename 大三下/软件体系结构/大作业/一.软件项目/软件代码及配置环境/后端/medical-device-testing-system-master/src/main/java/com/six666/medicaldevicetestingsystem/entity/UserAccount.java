package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("useraccount")
public class UserAccount {  //生成sql时会自动把大写前面加下划线，所以只能小写
    private int accountid;
    private String username;
    private String password;
    private String name;
    private String contact ;
    private String institution;
    private String accounttype;    //1为支持人员，2为检测人员
}
