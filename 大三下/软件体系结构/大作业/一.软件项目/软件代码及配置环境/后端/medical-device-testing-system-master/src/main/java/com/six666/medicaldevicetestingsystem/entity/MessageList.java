package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Date;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("messagelist")
public class MessageList {
    private int messageid;
    private int projectid;
    private int accountid;
    private String messagetype;
    private String state;
    private Date messagetime;
    private String message;
}
