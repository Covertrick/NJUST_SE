package com.six666.medicaldevicetestingsystem.service;

import com.six666.medicaldevicetestingsystem.dto.Order_DTO;
import com.six666.medicaldevicetestingsystem.entity.GoodsList;

import java.util.List;

public interface GoodsList_Service {
    boolean add_good_list(int order_id,int goods_id,String order_type,int goods_amount);
    List<Order_DTO> get_good_list(int order_id);
    boolean delete_good_list(int order_id);
    boolean change_goods_amount(int order_id,int goods_id, int goods_amount);
    List<GoodsList> get_goods_list(int order_id);
    boolean delete_good(int order_id, int good_id);
}
