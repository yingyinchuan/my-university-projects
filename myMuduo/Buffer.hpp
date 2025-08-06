#pragma once

#include "Common.hpp"

class Buffer : public noncopyable
{
public:
	Buffer(int length = 1024)
		: buffer_(length), reader_idx(0), writer_idx(0)
	{}

	uint64_t ReadAbleSize() const
	{
		assert(reader_idx <= writer_idx);
		return writer_idx - reader_idx;
	}

	void Write(const char* data, const uint64_t len)
	{
		if (len == 0) return;
		EnsureWriteable(len);
		copy(data, data + len, WriterPosition());
		MoveWriterOffset(len);
	}

	void WriteAsString(const string& str)
	{
		if (str.empty())
			return;

		Write(str.data(), str.size());
	}

	void WriteBuffer(Buffer& data)
	{
		Write(data.ReaderPosition(), data.ReadAbleSize());
	}

	void WriteAsBinary(const void* data, size_t size)
	{
		EnsureWriteable(size);
		memcpy(WriterPosition(), data, size);
		MoveWriterOffset(size);
	}

	void Read(char* const buffer, const uint64_t len)
	{
		if (len == 0) return;
		assert(len <= ReadAbleSize());
		const char* ptr = ReaderPosition();
		copy(ptr, ptr + len, buffer);
		MoveReaderOffset(len);
	}

	string ReadAsString(const uint64_t len)
	{
		assert(len <= ReadAbleSize());
		string buffer(len, '\0');
		Read(const_cast<char*>(buffer.data()), len);
		return buffer;
	}

	void ReadAsBinary(void* buffer, size_t size)
	{
		assert(size <= ReadAbleSize());
		const char* ptr = ReaderPosition();
		memcpy(buffer, ptr, size);
		MoveReaderOffset(size);
	}

	void Clear()
	{
		reader_idx = writer_idx = 0;
	}

	string GetLine()
	{
		char* pos = FindCRLF();
		if (pos == nullptr)
			return "";
		string line = ReadAsString(pos - ReaderPosition() + 1);
		return line;
	}

	char* ReaderPosition()
	{
		assert(reader_idx <= buffer_.size());
		return buffer_.data() + reader_idx;
	}

private:
	vector<char> buffer_;
	uint64_t reader_idx;
	uint64_t writer_idx;

	char* WriterPosition()
	{
		assert(writer_idx <= buffer_.size());
		return buffer_.data() + writer_idx;
	}

	uint64_t TailIdleSize()
	{
		assert(writer_idx <= buffer_.size());
		return buffer_.size() - writer_idx;
	}

	uint64_t HeadIdleSize()
	{
		assert(reader_idx <= buffer_.size());
		return reader_idx;
	}

	void MoveData()
	{
		uint64_t rsz = ReadAbleSize();
		copy(ReaderPosition(), ReaderPosition() + rsz, buffer_.data());
		reader_idx = 0;
		writer_idx = rsz;
	}

	void EnsureWriteable(const uint64_t len)
	{
		if (TailIdleSize() >= len)
			return;
		if (TailIdleSize() + HeadIdleSize() >= len)
			MoveData();
		else
			buffer_.resize(writer_idx + len);
	}

	void MoveWriterOffset(const uint64_t len)
	{
		if (len == 0) return;
		assert(len <= TailIdleSize());
		writer_idx += len;
	}

	void MoveReaderOffset(const uint64_t len)
	{
		if (len == 0) return;
		assert(len <= ReadAbleSize());
		reader_idx += len;
	}

	char* FindCRLF()
	{
		return (char*)memchr(ReaderPosition(), '\n', ReadAbleSize());
	}
};