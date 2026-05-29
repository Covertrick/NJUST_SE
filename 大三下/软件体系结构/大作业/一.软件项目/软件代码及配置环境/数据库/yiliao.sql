-- MySQL dump 10.13  Distrib 8.2.0, for Win64 (x86_64)
--
-- Host: localhost    Database: 03database
-- ------------------------------------------------------
-- Server version	8.2.0

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!50503 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `accountorder`
--

DROP TABLE IF EXISTS `accountorder`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `accountorder` (
  `OrderID` int NOT NULL AUTO_INCREMENT,
  `AccountID` int NOT NULL,
  `OrderType` enum('Equipment','Sample') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  `OrderState` enum('Finish','Ongoing','Preformed') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Ongoing',
  `OrderTime` datetime DEFAULT NULL,
  PRIMARY KEY (`OrderID`),
  KEY `AccountOrder_useraccount_FK` (`AccountID`),
  CONSTRAINT `AccountOrder_useraccount_FK` FOREIGN KEY (`AccountID`) REFERENCES `useraccount` (`AccountID`)
) ENGINE=InnoDB AUTO_INCREMENT=1000019 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `accountorder`
--

LOCK TABLES `accountorder` WRITE;
/*!40000 ALTER TABLE `accountorder` DISABLE KEYS */;
INSERT INTO `accountorder` VALUES (1000001,9000001,'Equipment','Finish','2021-03-03 05:55:00'),(1000002,9000001,'Sample','Ongoing','2020-02-29 16:08:00'),(1000003,9000002,'Equipment','Finish','2024-06-30 13:41:00'),(1000004,9000002,'Sample','Finish','2023-07-20 16:21:00'),(1000005,9000003,'Equipment','Preformed','2023-12-01 08:47:00'),(1000006,9000003,'Sample','Preformed','2021-05-22 09:10:00');
/*!40000 ALTER TABLE `accountorder` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `equipmentlist`
--

DROP TABLE IF EXISTS `equipmentlist`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `equipmentlist` (
  `EquipmentID` int NOT NULL AUTO_INCREMENT,
  `ProjectID` int NOT NULL,
  `EquipmentName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  PRIMARY KEY (`EquipmentID`),
  KEY `EquipmentList_project_FK` (`ProjectID`),
  CONSTRAINT `EquipmentList_project_FK` FOREIGN KEY (`ProjectID`) REFERENCES `project` (`ProjectID`)
) ENGINE=InnoDB AUTO_INCREMENT=3000027 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `equipmentlist`
--

LOCK TABLES `equipmentlist` WRITE;
/*!40000 ALTER TABLE `equipmentlist` DISABLE KEYS */;
INSERT INTO `equipmentlist` VALUES (2000001,4000001,'拉力试验机（1KN）'),(2000002,4000001,'断裂强力夹具'),(2000003,4000002,'拉力试验机（500N）'),(2000004,4000002,'抗刺穿强力夹具'),(2000005,4000003,'拉力试验机（1KN）'),(2000006,4000003,'接缝强力夹具');
/*!40000 ALTER TABLE `equipmentlist` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `equipmentscheme`
--

DROP TABLE IF EXISTS `equipmentscheme`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `equipmentscheme` (
  `SchemeID` int NOT NULL AUTO_INCREMENT,
  `EquipmentID` int NOT NULL,
  `Picture` int DEFAULT NULL,
  `SchemeNumber` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `Source` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `SchemeName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `SchemeDetail` int DEFAULT NULL,
  `EquipmentScheme` int DEFAULT NULL,
  PRIMARY KEY (`SchemeID`),
  KEY `EquipmentScheme_equipmentlist_FK` (`EquipmentID`),
  CONSTRAINT `EquipmentScheme_equipmentlist_FK` FOREIGN KEY (`EquipmentID`) REFERENCES `equipmentlist` (`EquipmentID`)
) ENGINE=InnoDB AUTO_INCREMENT=3000013 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `equipmentscheme`
--

LOCK TABLES `equipmentscheme` WRITE;
/*!40000 ALTER TABLE `equipmentscheme` DISABLE KEYS */;
INSERT INTO `equipmentscheme` VALUES (3000001,2000001,6000008,'GB/T 16825.1-2022','A公司','无源医疗器械（注输、护理和防护器械）拉力试验机（1KN）',6000002,3000001),(3000002,2000001,6000008,'GB/T 16825.1-2022','B公司','无源医疗器械（注输、护理和防护器械）拉力试验机（1KN）',6000002,3000002),(3000003,2000001,6000008,'GB/T 16825.1-2022','C公司','无源医疗器械（注输、护理和防护器械）拉力试验机（1KN）',6000002,3000003),(3000004,2000002,6000008,'GB/T 30064-2013','A公司','无源医疗器械（注输、护理和防护器械）断裂强力夹具',6000003,3000004),(3000005,2000002,6000008,'GB/T 30064-2013','D公司','无源医疗器械（注输、护理和防护器械）断裂强力夹具',6000003,3000005),(3000006,2000002,6000008,'GB/T 30064-2013','E公司','无源医疗器械（注输、护理和防护器械）断裂强力夹具',6000003,3000006),(3000007,2000003,6000016,'GB/T 20655-2006','B公司','无源医疗器械（注输、护理和防护器械）抗刺穿强力夹具',6000011,3000007),(3000008,2000003,6000016,'GB/T 20655-2006','E公司','无源医疗器械（注输、护理和防护器械）抗刺穿强力夹具',6000011,3000008),(3000009,2000003,6000016,'GB/T 20655-2006','F公司','无源医疗器械（注输、护理和防护器械）抗刺穿强力夹具',6000011,3000009),(3000010,2000004,6000016,'GB/T 20656-2006','A公司','无源医疗器械（注输、护理和防护器械）抗刺穿强力夹具',6000012,3000010),(3000011,2000005,6000024,'GB/T 20657-2006','B公司','无源医疗器械（注输、护理和防护器械）拉力试验机（1KN）',6000019,3000011),(3000012,2000006,6000024,'GB/T 20658-2006','F公司','无源医疗器械（注输、护理和防护器械）接缝强力夹具',6000020,3000012);
/*!40000 ALTER TABLE `equipmentscheme` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `goodslist`
--

DROP TABLE IF EXISTS `goodslist`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `goodslist` (
  `OrderID` int NOT NULL,
  `GoodsID` int NOT NULL,
  `OrderType` enum('Equipment','Sample') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  `GoodsAmount` int DEFAULT '1',
  PRIMARY KEY (`OrderID`,`GoodsID`),
  CONSTRAINT `GoodsList_accountorder_FK` FOREIGN KEY (`OrderID`) REFERENCES `accountorder` (`OrderID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `goodslist`
--

LOCK TABLES `goodslist` WRITE;
/*!40000 ALTER TABLE `goodslist` DISABLE KEYS */;
INSERT INTO `goodslist` VALUES (1000001,3000001,'Equipment',2),(1000001,3000002,'Equipment',2),(1000001,3000003,'Equipment',5),(1000002,5000001,'Sample',1),(1000003,3000001,'Equipment',1),(1000004,5000002,'Sample',1),(1000005,3000002,'Equipment',20),(1000006,5000002,'Sample',2),(1000006,5000003,'Sample',5);
/*!40000 ALTER TABLE `goodslist` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `messagelist`
--

DROP TABLE IF EXISTS `messagelist`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `messagelist` (
  `MessageID` int NOT NULL AUTO_INCREMENT,
  `ProjectID` int NOT NULL,
  `AccountID` int NOT NULL,
  `MessageType` enum('Offiers','Equipment','Sample','Stander') DEFAULT NULL,
  `State` enum('Finish','Ongoing') DEFAULT 'Ongoing',
  `MessageTime` datetime NOT NULL,
  `Message` text NOT NULL,
  PRIMARY KEY (`MessageID`),
  KEY `MessageList_project_FK` (`ProjectID`),
  KEY `messagelist_useraccount_FK` (`AccountID`),
  CONSTRAINT `MessageList_project_FK` FOREIGN KEY (`ProjectID`) REFERENCES `project` (`ProjectID`),
  CONSTRAINT `messagelist_useraccount_FK` FOREIGN KEY (`AccountID`) REFERENCES `useraccount` (`AccountID`)
) ENGINE=InnoDB AUTO_INCREMENT=8000008 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `messagelist`
--

LOCK TABLES `messagelist` WRITE;
/*!40000 ALTER TABLE `messagelist` DISABLE KEYS */;
INSERT INTO `messagelist` VALUES (8000001,4000001,9000001,'Sample','Ongoing','2024-08-15 14:32:00','实验室环境控制系统出现了异常，温湿度波动较大，影响实验结果，请尽快检查设备。'),(8000002,4000001,9000002,'Offiers','Finish','2024-08-17 15:50:00','设备运行正常，但偶尔出现微弱噪音，建议检查传动部件。'),(8000003,4000002,9000001,'Equipment','Finish','2024-01-01 08:47:00','实验过程中使用的化学试剂出现不稳定反应，怀疑试剂过期或存储不当。'),(8000004,4000002,9000002,'Stander','Ongoing','2024-01-05 12:41:00','实验室气体排放系统未按规定检查，可能存在隐患，请尽快安排维护。'),(8000005,4000002,9000002,'Offiers','Ongoing','2024-01-22 19:13:00','样品的抗压强度符合要求，测试通过，已准备好发送给客户。'),(8000006,4000003,9000003,'Stander','Finish','2024-10-15 15:25:00','仪器设备的显示屏显示不清晰，可能是接触不良，建议重新连接。'),(8000007,4000003,9000003,'Offiers','Ongoing','2024-10-30 10:15:00','样品在进行抗氧化测试时，结果不符合预期，需要重新审查实验设计。');
/*!40000 ALTER TABLE `messagelist` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `project`
--

DROP TABLE IF EXISTS `project`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `project` (
  `ProjectID` int NOT NULL AUTO_INCREMENT,
  `ProjectName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `ProjectTime` datetime DEFAULT NULL,
  `ProjectType` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `Categories` varchar(100) DEFAULT NULL,
  `StandardNumber` varchar(50) DEFAULT NULL,
  PRIMARY KEY (`ProjectID`)
) ENGINE=InnoDB AUTO_INCREMENT=4000004 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `project`
--

LOCK TABLES `project` WRITE;
/*!40000 ALTER TABLE `project` DISABLE KEYS */;
INSERT INTO `project` VALUES (4000001,'断裂强力','2024-08-15 14:32:00','医用一次性防护服','无源医疗器械（注输、护理和防护器械）','GB 19082-2023 4.3.2'),(4000002,'抗刺穿强力','2023-12-01 08:47:00','医用一次性防护服','无源医疗器械（注输、护理和防护器械）','GB 19082-2023 4.3.3'),(4000003,'接缝强力','2024-10-11 12:25:00','医用一次性防护服','无源医疗器械（注输、护理和防护器械）','GB 19082-2023 4.3.4');
/*!40000 ALTER TABLE `project` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `projectfile`
--

DROP TABLE IF EXISTS `projectfile`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `projectfile` (
  `FileID` int NOT NULL AUTO_INCREMENT,
  `ProjectID` int NOT NULL,
  `FileType` enum('TrainVideo','AssessmentVideo','Picture','Paper','AssessmentPaper','Regulations','EquipmentScheme','ComparePlan') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  `FileAddress` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  `FileName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  PRIMARY KEY (`FileID`),
  KEY `ProjectFile_project_FK` (`ProjectID`),
  CONSTRAINT `ProjectFile_project_FK` FOREIGN KEY (`ProjectID`) REFERENCES `project` (`ProjectID`)
) ENGINE=InnoDB AUTO_INCREMENT=6000035 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `projectfile`
--

LOCK TABLES `projectfile` WRITE;
/*!40000 ALTER TABLE `projectfile` DISABLE KEYS */;
INSERT INTO `projectfile` VALUES (6000001,4000001,'Regulations','D:/files/4000001/4000001项目规程.pdf','4000001项目规程'),(6000002,4000001,'EquipmentScheme','D:/files/4000001/拉力试验机（1KN）设备方案.pdf','拉力试验机（1KN）设备方案'),(6000003,4000001,'EquipmentScheme','D:/files/4000001/断裂强力夹具设备方案.pdf','断裂强力夹具设备方案'),(6000004,4000001,'ComparePlan','D:/files/4000001/4000001对比实验方案1.pdf','4000001对比实验方案1'),(6000005,4000001,'ComparePlan','D:/files/4000001/4000001对比实验方案2.pdf','4000001对比实验方案2'),(6000006,4000001,'ComparePlan','D:/files/4000001/4000001对比实验方案3.pdf','4000001对比实验方案3'),(6000007,4000001,'TrainVideo','D:/files/4000001/4000001培训视频.avi','4000001培训视频'),(6000008,4000001,'Picture','D:/files/4000001/4000001记录图片.jpg','4000001记录图片'),(6000009,4000001,'Paper','D:/files/4000001/4000001paper.pdf','4000001paper'),(6000010,4000002,'Regulations','D:/files/4000002/4000002项目规程.pdf','4000002项目规程'),(6000011,4000002,'EquipmentScheme','D:/files/4000002/拉力试验机（500N）设备方案.pdf','拉力试验机（500N）设备方案'),(6000012,4000002,'EquipmentScheme','D:/files/4000002/抗刺穿强力夹具.pdf','抗刺穿强力夹具设备方案'),(6000013,4000002,'ComparePlan','D:/files/4000002/4000002对比实验方案1.pdf','4000002对比实验方案1'),(6000014,4000002,'ComparePlan','D:/files/4000002/4000002对比实验方案2.pdf','4000002对比实验方案2'),(6000015,4000002,'TrainVideo','D:/files/4000002/4000002培训视频.avi','4000002培训视频'),(6000016,4000002,'Picture','D:/files/4000002/4000002记录图片.jpg','4000001记录图片'),(6000017,4000002,'Paper','D:/files/4000002/4000002paper.pdf','4000002paper'),(6000018,4000003,'Regulations','D:/files/4000003/4000003项目规程.pdf','4000003项目规程'),(6000019,4000003,'EquipmentScheme','D:/files/4000003/拉力试验机（1KN）设备方案.pdf','拉力试验机（1KN）设备方案'),(6000020,4000003,'EquipmentScheme','D:/files/4000003/接缝强力夹具设备方案.pdf','接缝强力夹具设备方案'),(6000021,4000003,'ComparePlan','D:/files/4000003/4000003对比实验方案1.pdf','4000003对比实验方案1'),(6000022,4000003,'ComparePlan','D:/files/4000003/4000003对比实验方案2.pdf','4000003对比实验方案2'),(6000023,4000003,'TrainVideo','D:/files/4000003/4000003培训视频.avi','4000003培训视频'),(6000024,4000003,'Picture','D:/files/4000003/4000003记录图片.jpg','4000003记录图片'),(6000025,4000003,'Paper','D:/files/4000003/4000003paper.pdf','4000003paper'),(6000026,4000001,'AssessmentVideo','D:/files/4000001/9000001Video.avi','9000001Video'),(6000027,4000001,'AssessmentPaper','D:/files/4000001/4000001Paper.pdf','9000001Paper'),(6000028,4000001,'AssessmentVideo','D:/files/4000001/4000002Video.avi','9000002Video'),(6000029,4000001,'AssessmentPaper','D:/files/4000001/4000002Paper.pdf','9000002Paper'),(6000030,4000002,'AssessmentVideo','D:/files/4000002/4000001Video.avi','9000001Video'),(6000031,4000002,'AssessmentPaper','D:/files/4000002/4000001Paper.pdf','9000001Paper'),(6000032,4000002,'AssessmentPaper','D:/files/4000002/4000002Paper.pdf','9000002Paper'),(6000033,4000003,'AssessmentVideo','D:/files/4000003/4000001Video.avi','9000003Video'),(6000034,4000003,'AssessmentPaper','D:/files/4000003/4000001Paper.pdf','9000001Paper');
/*!40000 ALTER TABLE `projectfile` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `projectofficers`
--

DROP TABLE IF EXISTS `projectofficers`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `projectofficers` (
  `ProjectID` int NOT NULL,
  `AccountID` int NOT NULL,
  `training` enum('Finish','Ongoing') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Ongoing',
  `examination` enum('Finish','Ongoing') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Ongoing',
  `TrainingEndTime` datetime DEFAULT NULL,
  `ExaminationEndTime` datetime DEFAULT NULL,
  `AssessmentVideo` int DEFAULT NULL,
  `AssessmentVideoStatus` enum('Unupload','Audit','Reject','Pass') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Unupload',
  `AssessmentPaper` int DEFAULT NULL,
  `AssessmentPaperStatus` enum('Unupload','Audit','Reject','Pass') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Unupload',
  PRIMARY KEY (`ProjectID`,`AccountID`),
  KEY `projectOffiers_useraccount_FK` (`AccountID`),
  CONSTRAINT `projectOffiers_project_FK` FOREIGN KEY (`ProjectID`) REFERENCES `project` (`ProjectID`),
  CONSTRAINT `projectOffiers_useraccount_FK` FOREIGN KEY (`AccountID`) REFERENCES `useraccount` (`AccountID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `projectofficers`
--

LOCK TABLES `projectofficers` WRITE;
/*!40000 ALTER TABLE `projectofficers` DISABLE KEYS */;
INSERT INTO `projectofficers` VALUES (4000001,9000001,'Finish','Finish','2024-08-30 00:00:00','2024-09-05 00:00:00',6000026,'Pass',6000027,'Pass'),(4000001,9000002,'Finish','Ongoing','2023-11-24 16:00:00',NULL,6000028,'Audit',6000028,'Reject'),(4000002,9000001,'Finish','Finish','2024-09-01 14:00:00','2024-09-16 15:00:00',6000030,'Pass',6000031,'Pass'),(4000002,9000002,'Finish','Ongoing','2024-10-25 00:00:00',NULL,NULL,'Unupload',6000032,'Audit'),(4000003,9000001,'Finish','Ongoing','2023-11-24 15:00:00',NULL,6000033,'Unupload',6000034,'Pass'),(4000003,9000002,'Ongoing','Ongoing',NULL,NULL,NULL,'Unupload',NULL,'Unupload');
/*!40000 ALTER TABLE `projectofficers` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `projecttest`
--

DROP TABLE IF EXISTS `projecttest`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `projecttest` (
  `TestID` int NOT NULL AUTO_INCREMENT,
  `ProjectID` int NOT NULL,
  `Epoch` int NOT NULL,
  `State` enum('Finish','Ongoing') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Ongoing',
  `TestTime` datetime NOT NULL,
  PRIMARY KEY (`TestID`),
  KEY `ProjectTest_project_FK` (`ProjectID`),
  CONSTRAINT `ProjectTest_project_FK` FOREIGN KEY (`ProjectID`) REFERENCES `project` (`ProjectID`)
) ENGINE=InnoDB AUTO_INCREMENT=7000008 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `projecttest`
--

LOCK TABLES `projecttest` WRITE;
/*!40000 ALTER TABLE `projecttest` DISABLE KEYS */;
INSERT INTO `projecttest` VALUES (7000001,4000001,1,'Finish','2024-08-20 14:32:00'),(7000002,4000001,2,'Finish','2024-08-30 08:47:00'),(7000003,4000001,3,'Ongoing','2024-09-05 08:45:00'),(7000004,4000002,1,'Finish','2023-12-14 14:21:00'),(7000005,4000002,2,'Ongoing','2023-12-25 15:35:00'),(7000006,4000003,1,'Finish','2023-10-16 14:50:00'),(7000007,4000003,2,'Finish','2023-11-04 09:45:00');
/*!40000 ALTER TABLE `projecttest` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `samplelist`
--

DROP TABLE IF EXISTS `samplelist`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `samplelist` (
  `SampleID` int NOT NULL AUTO_INCREMENT,
  `ProjectID` int NOT NULL,
  `Source` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `SampleNumber` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `SampleName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `Model` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `TypeName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  PRIMARY KEY (`SampleID`),
  KEY `SampleList_project_FK` (`ProjectID`),
  CONSTRAINT `SampleList_project_FK` FOREIGN KEY (`ProjectID`) REFERENCES `project` (`ProjectID`)
) ENGINE=InnoDB AUTO_INCREMENT=5000005 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `samplelist`
--

LOCK TABLES `samplelist` WRITE;
/*!40000 ALTER TABLE `samplelist` DISABLE KEYS */;
INSERT INTO `samplelist` VALUES (5000001,4000001,'3M','GB 19083-2023','普通口罩','3M 1820','医用防护口罩'),(5000002,4000002,'3M','GB 19083-2023','N95口罩','3M 8210','医用防护口罩'),(5000003,4000002,'Aker','GB 19082-2023','普通型防护服','Type 4','医用一次性防护服'),(5000004,4000003,'Acrylic','GB 19082-2023','高防护型防护服','Type 5','医用一次性防护服');
/*!40000 ALTER TABLE `samplelist` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `testoffiers`
--

DROP TABLE IF EXISTS `testoffiers`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `testoffiers` (
  `TestID` int NOT NULL,
  `AccountID` int NOT NULL,
  PRIMARY KEY (`TestID`,`AccountID`),
  CONSTRAINT `ProjectTest_projecttest_FK` FOREIGN KEY (`TestID`) REFERENCES `projecttest` (`TestID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `testoffiers`
--

LOCK TABLES `testoffiers` WRITE;
/*!40000 ALTER TABLE `testoffiers` DISABLE KEYS */;
INSERT INTO `testoffiers` VALUES (7000001,9000001),(7000001,9000002),(7000002,9000001),(7000002,9000002),(7000003,9000001),(7000003,9000002),(7000004,9000001),(7000004,9000002),(7000005,9000001),(7000005,9000002),(7000006,9000001),(7000006,9000002),(7000007,9000001),(7000007,9000002);
/*!40000 ALTER TABLE `testoffiers` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `useraccount`
--

DROP TABLE IF EXISTS `useraccount`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `useraccount` (
  `AccountID` int NOT NULL AUTO_INCREMENT,
  `UserName` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `PassWord` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  `Name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `Contact` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci DEFAULT NULL,
  `Institution` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL,
  `AccountType` enum('Supportstaff','Experimenters') CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci NOT NULL DEFAULT 'Supportstaff',
  PRIMARY KEY (`AccountID`)
) ENGINE=InnoDB AUTO_INCREMENT=9000004 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `useraccount`
--

LOCK TABLES `useraccount` WRITE;
/*!40000 ALTER TABLE `useraccount` DISABLE KEYS */;
INSERT INTO `useraccount` VALUES (9000001,'Zhang','@abc001','张三','13800000001','A公司','Experimenters'),(9000002,'Li','@abc002','李四','13800000002','B公司','Experimenters'),(9000003,'Wang','@abc003','王五','13800000003','C公司','Supportstaff');
/*!40000 ALTER TABLE `useraccount` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Dumping routines for database '03database'
--
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2024-11-30 19:36:30
