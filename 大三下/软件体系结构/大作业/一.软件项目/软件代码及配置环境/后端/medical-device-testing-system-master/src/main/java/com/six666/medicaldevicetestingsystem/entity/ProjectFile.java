package com.six666.medicaldevicetestingsystem.entity;

import com.baomidou.mybatisplus.annotation.IdType;
import com.baomidou.mybatisplus.annotation.TableId;
import com.baomidou.mybatisplus.annotation.TableName;
import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
@TableName("ProjectFile")
public class ProjectFile {
    @TableId(value = "fileid", type = IdType.AUTO)
    int fileid;
    int projectid;
    String filetype;
    String fileaddress;
    String filename;
}
