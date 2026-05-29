package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("goodslist")
public class GoodsList {
    int Orderid;
    int Goodsid;
    String Ordertype;
    int Goodsamount;
}
