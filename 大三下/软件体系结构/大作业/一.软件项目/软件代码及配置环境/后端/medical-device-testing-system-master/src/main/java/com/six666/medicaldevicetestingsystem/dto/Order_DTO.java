package com.six666.medicaldevicetestingsystem.dto;

import com.six666.medicaldevicetestingsystem.entity.GoodsList;
import lombok.Data;

import java.util.Date;
import java.util.List;

@Data
public class Order_DTO {
    int order_id;
    int account_id;
    String account_name;
    String order_type;
    String order_state;
    Date order_time;
    List<GoodsList> goods_list;
}
