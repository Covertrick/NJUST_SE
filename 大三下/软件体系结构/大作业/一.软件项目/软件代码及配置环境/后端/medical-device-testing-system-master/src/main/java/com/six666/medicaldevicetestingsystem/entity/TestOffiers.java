package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("testoffiers")
public class TestOffiers {
    private int testid;
    private int accountid;
}
