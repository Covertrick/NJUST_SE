package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

import java.util.Date;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("accountorder")
public class AccountOrder {
    int Orderid;
    int Accountid;
    String Ordertype;
    String Orderstate;
    Date Ordertime;
}
